// LogicFlow: a digital logic and analog signal simulator
// CS/CE 224/272 OOP, Fall 2026, Habib University
// Arsheel Abbas, Hatim Shabbir, Rushan Ali

#include <filesystem>
#include <iostream>
#include <string>
#include "LogicFlowApp.h"

using namespace std;

// Looks for a folder next to where the program is run from, or next to the program itself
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
