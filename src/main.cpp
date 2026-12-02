#include "suite.hpp"

#include <iostream>

int main(int argc, char **argv) 
{
    try 
    {
        const auto matrix = MatrixReader{}.read("matrix.conf");
        const auto options = RunOptions::parse(argc, argv, matrix);
        const ReportWriter writer(std::cout, std::cerr);

        if (options.help) {
            writer.help(matrix);
            return 0;
        }

        return Suite(fs::current_path(), matrix, options, writer).run();
    } catch (const std::exception &error) 
    {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
