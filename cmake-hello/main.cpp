#include <cstring>
#include <fstream>
#include <iostream>
#include <string>

static int print_file(const char *path)
{
    std::ifstream file(path);
    std::string line;
    if (!file) { std::cerr << "cannot open " << path << "\n"; return 1; }
    while (std::getline(file, line)) std::cout << line << "\n";
    return 0;
}

int main(int argc, char **argv)
{
    if (argc > 1 && std::strcmp(argv[1], "-v") == 0)
        return print_file("resources/about.txt");
    return print_file("resources/greeting.txt");
}
