// Authors: Arsheel Abbas (Member A), Rushan Ali (Member C)
#include <filesystem>
#include <iostream>
#include <string>
#include "LogicFlowApp.h"

using namespace std;

static string findFolder(const string& name, const string& programPath)
{
    filesystem::path programFolder = filesystem::absolute(filesystem::path(programPath)).parent_path();
    const filesystem::path candidates[] = {name, filesystem::path("..") / name, programFolder / name, programFolder / ".." / name};

    for (const filesystem::path& candidate : candidates)
    {
        error_code problem;

        if (filesystem::is_directory(candidate, problem))
        {
            return candidate.string();
        }
    }

    return name;
}

int main(int argc, char* argv[])
{
    string assetFolder = findFolder("assets", argv[0]);
    string exampleFolder = findFolder("examples", argv[0]);
    string startFile = argc > 1 ? argv[1] : "";

    LogicFlowApp app(assetFolder, exampleFolder);

    if (!app.isReady())
    {
        cerr << "LogicFlow could not load its pictures or font from " << assetFolder << "." << endl;
        cerr << "Run it from the LogicFlow project folder, e.g.  ./LogicFlow" << endl;
        return 1;
    }

    return app.run(startFile);
}
