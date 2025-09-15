// ML_RCS.h
#pragma once

#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <map>
#include <set>
#include <algorithm>
#include <unordered_map>
#include "blif2verilog.h"
#include "ASAP.h"
#include "ALAP.h"

using namespace std;

// 生成ILP文件的核心函数
void generate_ILP_file(const Model& model) {
    // 1. 获取ASAP和ALAP调度结果
    map<string, int> node_asap_cycle;
    map<string, int> node_alap_cycle;
    map<string, int> node_type; // 节点类型: 0=AND, 1=OR, 2=NOT
    set<string> all_nodes;

    // 获取ASAP调度结果
    vector<vector<string>> asap_output;
    map<string, node> m_asap;
    {
        vector<vector<string>> inData;
        input(inData, "output.txt");
        initData(m_asap, inData);
        ASAP(asap_output, m_asap);
    }

    // 获取ALAP调度结果
    vector<vector<string>> alap_output;
    map<string, node> m_alap;
    {
        vector<vector<string>> inData;
        input(inData, "output.txt");
        initData(m_alap, inData);
        ALAP(alap_output, m_alap);
        reverse(alap_output.begin(), alap_output.end());
    }

    // 解析ASAP结果
    int total_cycles = 0;
    for (int cycle = 0; cycle < asap_output.size(); cycle++) {
        if (cycle == 0) continue; // 跳过标题行
        for (const string& node : asap_output[cycle]) {
            node_asap_cycle[node] = cycle - 1; // 调整索引
            all_nodes.insert(node);

            // 确定节点类型
            if (find(model.and_assign.begin(), model.and_assign.end(), node) != model.and_assign.end()) {
                node_type[node] = 0;
            }
            else if (find(model.or_assign.begin(), model.or_assign.end(), node) != model.or_assign.end()) {
                node_type[node] = 1;
            }
            else if (find(model.not_assign.begin(), model.not_assign.end(), node) != model.not_assign.end()) {
                node_type[node] = 2;
            }
        }
        total_cycles = max(total_cycles, cycle);
    }

    // 解析ALAP结果
    for (int cycle = 0; cycle < alap_output.size(); cycle++) {
        if (cycle == 0) continue; // 跳过标题行
        for (const string& node : alap_output[cycle]) {
            node_alap_cycle[node] = cycle - 1; // 调整索引
            all_nodes.insert(node);
        }
    }

    // 添加虚拟输出节点
    const string virtual_node = "A";
    int max_cycle = 0;
    for (const auto& pair : node_alap_cycle) {
        max_cycle = max(max_cycle, pair.second);
    }
    node_asap_cycle[virtual_node] = max_cycle;
    node_alap_cycle[virtual_node] = max_cycle;
    all_nodes.insert(virtual_node);

    // 2. 获取依赖关系
    Relationships dependencies;
    for (const auto& biaodashi : model.biaodashis) {
        Relationships rel = assignRelationship(biaodashi);
        for (const auto& pair : rel.predecessors) {
            dependencies.predecessors[pair.first].insert(
                dependencies.predecessors[pair.first].end(),
                pair.second.begin(),
                pair.second.end()
            );
        }
        for (const auto& pair : rel.successors) {
            dependencies.successors[pair.first].insert(
                dependencies.successors[pair.first].end(),
                pair.second.begin(),
                pair.second.end()
            );
        }
    }

    // 3. 生成.lp文件
    ofstream out("output.lp");

    // 目标函数
    out << "Min\n";
    for (int t = node_asap_cycle[virtual_node]; t <= node_alap_cycle[virtual_node]; t++) {
        out << (t + 1) << " X" << virtual_node << (t + 1);
        if (t < node_alap_cycle[virtual_node]) out << " + ";
    }
    out << "\nSubject To\n";

    // 开始时间约束
    out << "\\ 开始时间约束\n";
    for (const string& node : all_nodes) {
        if (node == virtual_node) continue;

        int asap = node_asap_cycle[node];
        int alap = node_alap_cycle[node];

        out << "  ";
        for (int t = asap; t <= alap; t++) {
            out << "X" << node << (t + 1);
            if (t < alap) out << " + ";
        }
        out << " = 1\n";
    }
    out << "  X" << virtual_node << (max_cycle + 1) << " = 1\n";

    // 顺序依赖约束
    out << "\\ 顺序依赖约束\n";
    for (const auto& pair : dependencies.successors) {
        const string& u = pair.first;
        for (const string& v : pair.second) {
            // 只处理实际存在的节点
            if (all_nodes.find(u) == all_nodes.end() ||
                all_nodes.find(v) == all_nodes.end()) {
                continue;
            }

            // 获取节点延迟
            int delay = 0;
            if (node_type.find(u) != node_type.end()) {
                switch (node_type[u]) {
                case 0: delay = 2; break; // AND
                case 1: delay = 3; break; // OR
                case 2: delay = 1; break; // NOT
                }
            }

            // 生成约束
            out << "  ";
            for (int t_v = node_asap_cycle[v]; t_v <= node_alap_cycle[v]; t_v++) {
                out << (t_v + 1) << " X" << v << (t_v + 1);
                if (t_v < node_alap_cycle[v]) out << " + ";
            }
            out << " - ";

            for (int t_u = node_asap_cycle[u]; t_u <= node_alap_cycle[u]; t_u++) {
                out << t_u + 1 << " X" << u << (t_u + 1);
                if (t_u < node_alap_cycle[u]) out << " - ";
            }
            out << " >= " << delay << "\n";
        }
    }

    // 虚拟节点依赖约束
    for (const string& output : model.outputs) {
        if (all_nodes.find(output) != all_nodes.end()) {
            int delay = 0;
            if (node_type.find(output) != node_type.end()) {
                switch (node_type[output]) {
                case 0: delay = 2; break;
                case 1: delay = 3; break;
                case 2: delay = 1; break;
                }
            }

            out << "  " << (max_cycle + 1) << " X" << virtual_node << (max_cycle + 1)
                << " - ";

            for (int t = node_asap_cycle[output]; t <= node_alap_cycle[output]; t++) {
                out << (t + 1) << " X" << output << (t + 1);
                if (t < node_alap_cycle[output]) out << " - ";
            }
            out << " >= " << delay << "\n";
        }
    }

    // 资源约束
    out << "\\ 资源约束\n";
    const int and_max = 2;
    const int or_max = 2;
    const int not_max = 1;

    for (int cycle = 0; cycle <= max_cycle; cycle++) {
        vector<string> and_nodes, or_nodes, not_nodes;

        for (const string& node : all_nodes) {
            if (node == virtual_node) continue;

            int asap = node_asap_cycle[node];
            int alap = node_alap_cycle[node];

            if (cycle < asap || cycle > alap) continue;

            if (node_type.find(node) != node_type.end()) {
                switch (node_type[node]) {
                case 0: and_nodes.push_back(node); break;
                case 1: or_nodes.push_back(node); break;
                case 2: not_nodes.push_back(node); break;
                }
            }
        }

        // AND约束
        if (!and_nodes.empty()) {
            out << "  ";
            for (int i = 0; i < and_nodes.size(); i++) {
                out << "X" << and_nodes[i] << (cycle + 1);
                if (i < and_nodes.size() - 1) out << " + ";
            }
            out << " <= " << and_max << "\n";
        }

        // OR约束
        if (!or_nodes.empty()) {
            out << "  ";
            for (int i = 0; i < or_nodes.size(); i++) {
                out << "X" << or_nodes[i] << (cycle + 1);
                if (i < or_nodes.size() - 1) out << " + ";
            }
            out << " <= " << or_max << "\n";
        }

        // NOT约束
        if (!not_nodes.empty()) {
            out << "  ";
            for (int i = 0; i < not_nodes.size(); i++) {
                out << "X" << not_nodes[i] << (cycle + 1);
                if (i < not_nodes.size() - 1) out << " + ";
            }
            out << " <= " << not_max << "\n";
        }
    }

    // 二进制变量声明
    out << "Binary\n";
    for (const string& node : all_nodes) {
        int asap = node_asap_cycle[node];
        int alap = node_alap_cycle[node];

        for (int t = asap; t <= alap; t++) {
            out << "X" << node << (t + 1) << "\n";
        }
    }
    out << "End\n";

    cout << "Generated CPLEX LP file: output.lp" << endl;
}