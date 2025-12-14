#include <iostream>
#include <string>
#include <vector>
#include <sstream>
#include <unordered_set>
#include <unistd.h>
#include <cstdlib>

using namespace std;

vector<string> tokenize(const string &input) {
    stringstream ss(input);
    string word;
    vector<string> tokens;
    while (ss >> word) {
        tokens.push_back(word);
    }
    return tokens;
}

const unordered_set<string> BUILTINS = {
    "echo",
    "exit",
    "type"
};

vector<string> split_path(const string &path) {
    vector<string> dirs;
    stringstream ss(path);
    string dir;
    while (getline(ss, dir, ':'))
        dirs.push_back(dir);
    return dirs;
}

bool is_exec(const string &file) {
    return access(file.c_str(), X_OK) == 0;
}

string find_in_path(const string &cmd) {
    // If command contains "/", don't search PATH
    if (cmd.find('/') != string::npos) {
        if (is_exec(cmd)) return cmd;
        return "";
    }

    string path = getenv("PATH") ? getenv("PATH") : "";
    auto dirs = split_path(path);

    for (auto &dir : dirs) {
        string full = dir + "/" + cmd;
        if (is_exec(full)) return full;
    }

    return "";
}

int main() {
    cout << unitbuf;
    cerr << unitbuf;

    while (true) {
        cout << "$ ";

        string command_line;
        if (!getline(cin, command_line))
            break;

        auto tokens = tokenize(command_line);
        if (tokens.empty())
            continue;

        string cmd = tokens[0];

        // ---- type builtin ----
        if (cmd == "type") {
            if (tokens.size() < 2) {
                cout << "type: missing operand" << endl;
                continue;
            }

            string target = tokens[1];

            if (BUILTINS.count(target)) {
                cout << target << " is a shell builtin" << endl;
            } else {
                string found = find_in_path(target);
                if (!found.empty()) {
                    cout << target << " is " << found << endl;
                } else {
                    cout << target << ": not found" << endl;
                }
            }
            continue;
        }

        // ---- exit builtin ----
        if (cmd == "exit")
            break;

        // ---- echo builtin ----
        if (cmd == "echo") {
            for (size_t i = 1; i < tokens.size(); i++) {
                cout << tokens[i];
                if (i + 1 < tokens.size())
                    cout << " ";
            }
            cout << endl;
            continue;
        }

        // fallback
        cout << cmd << ": command not found" << endl;
    }
}
