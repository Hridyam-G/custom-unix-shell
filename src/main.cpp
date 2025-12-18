#include <iostream>
#include <string>
#include <vector>
#include <sstream>
#include <unordered_set>
#include <cstdlib>

#ifdef _WIN32
    #include <io.h>
    #define access _access
    #define X_OK 0
#else
    #include <unistd.h>
    #include <sys/types.h>
    #include <sys/wait.h>
#endif
#include <cstring>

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
    "type",
    "pwd",
    "cd"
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

vector<char*> make_argv(const vector<string>& tokens){
    vector<char*> argv;
    for(const auto& t : tokens){
        argv.push_back(const_cast<char*>(t.c_str()));
    }
    argv.push_back(nullptr);
    return argv;
}

void run_external(const vector<string>& tokens) {
    pid_t pid = fork();

    if (pid == 0) {
        // child
        auto argv = make_argv(tokens);
        execvp(argv[0], argv.data());

        if (errno == ENOENT) {
        std::cerr << argv[0] << ": command not found\n";
        } else {
        perror("execvp");
        }
        exit(1);
    }
    else if (pid > 0) {
        // parent
        waitpid(pid, nullptr, 0);
    }
    else {
        perror("fork");
    }
}

int builtin_pwd() {
    char* cwd = getcwd(nullptr, 0); // malloc'd
    if (cwd) {
        std::cout << cwd << std::endl;
        free(cwd);
        return 0;
    } else {
        perror("pwd");
        return 1;
    }
}

int builtin_cd(const vector<string>& tokens){

    const string& path = tokens[1];

    if(path =="~"){
        const char* home=getenv("HOME");
        if (chdir(home) != 0) {
            perror("cd");
            return 1;
        }
        return 0;
    }

    if (chdir(path.c_str()) != 0) {
        std::cerr << "cd: " << path << ": " << strerror(errno) << std::endl;
        return 1;
    }

    return 0;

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

        //-----pwd builtin-----
        if (cmd == "pwd") {
            builtin_pwd();
            continue;
        }

        //------cd builtin-----
        if (cmd == "cd") {
            builtin_cd(tokens);
            continue;
        }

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

        // ----(external)program execution -----
        run_external(tokens);
    }
}
