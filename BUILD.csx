// SPDX-License-Identifier: LicenseRef-PMP-NRL-1.0
using Progmasoft.Tazel.Dsl.Build.Prelude;

CC.Executable("globmatch", new()
{
    Sources = ["src/main.c"],
    IncludeDirectories = ["include"],
    CCompilerOptions = ["-std=c99", "-Wall", "-Wextra", "-Wpedantic", "-Werror"],
});

CC.Test("test_globmatch", new()
{
    Sources = ["tests/test_globmatch.c"],
    IncludeDirectories = ["include"],
    CCompilerOptions = ["-std=c99", "-Wall", "-Wextra", "-Wpedantic", "-Werror"],
});
