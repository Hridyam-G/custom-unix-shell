#include <iostream>
#include <string>
#include <vector>
#include <sstream>
#include <unordered_set>
#include <unistd.h>

std::vector<std::string> tokenize(const std::string &input)
{
  std::stringstream ss(input);
  std::string word;
  std::vector<std::string> tokens;
  while (ss >> word)
  {
    tokens.push_back(word);
  }
  return tokens;
}

const std::unordered_set<std::string> BUILTINS = {
    "echo",
    "exit",
    "type"};

std::vector<std::string> split_path(const std::string &path)
{
  std::vector<std::string> dirs;
  std::stringstream ss(path);
  std::string dir;
  while (std::getline(ss, dir, ':'))
    dirs.push_back(dir);
  return dirs;
}

bool is_exec(const std::string &file)
{
  return access(file.c_str(), X_OK) == 0;
}

std::string find_in_path(const std::string &cmd)
{
  if (cmd.find('/') != string::npos)
  {
    if (is_exec(cmd))
      return cmd;
    return "";
  }

  std::string path = getenv("PATH") ? getenv("PATH") : "";
              auto dirs = split_path(path);

  for (auto &dir : dirs)
  {
    std::string full = dir + "/" + cmd ;
     if (is_exec(full)) return full;
  }

  return "";
}

int main()
{
  // Flush after every std::cout / std:cerr
  std::cout << std::unitbuf;
  std::cerr << std::unitbuf;

  const char *p = getenv("PATH");
  std::string path = p ? p : "";

  // TODO: Uncomment the code below to pass the first stage
  while (true)
  {
    std::cout << "$ ";

    std::string command_line;
    if (!std::getline(std::cin, command_line))
      break;

    auto tokens = tokenize(command_line);
    if (tokens.empty())
      continue;
    std::string cmd = tokens[0];

    // type built in
    if (cmd == "type")
    {
      if (BUILTINS.count(tokens[1]))
      {
        std::cout << tokens[1] << " is a shell builtin" << std::endl;
      }else{
        string found = find_in_path(tokens[1]);
      if (!found.empty())
      {
        cout << tokens[1] << "is" << found << endl;
      }
      else
      {
        std::cout << tokens[1] << ": not found" << std::endl;
      }
      }
      continue;
    }

    // exit built-in
    if (cmd == "exit")
      break;
    // echo built-in
    if (cmd == "echo")
    {
      for (size_t i = 1; i < tokens.size(); i++)
      {
        std::cout << tokens[i];
        if (i + 1 < tokens.size())
          std::cout << " ";
      }
      std::cout << std ::endl;
      continue;
    }

    std::cout << cmd << ": command not found" << std::endl;
  }
}
