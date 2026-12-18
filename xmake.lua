add_rules("mode.release", "mode.debug")
set_languages("c++23")

-- gcc is faster, but i do lose the usage of module: private;
set_toolchains("gcc")

add_rules("plugin.compile_commands.autoupdate", {outputdir = ".vscode", lsp = "clangd"})

set_policy("build.c++.modules", true)
set_policy("build.c++.modules.std", true)
set_policy("build.optimization.lto",true)

add_requires("raylib")

target("learncpp")
    set_kind("binary")
    add_packages("raylib")
    add_files("src/*.cpp", "src/*.cppm")

    if is_mode("release") then
        add_cxxflags("-march=native", "-ffast-math")
    end

    if is_mode("debug") then
        set_optimize("faster")
        add_cxxflags("-march=native", "-ffast-math")
        -- GCC equivalent of clang -Rpass*=loop-vectorize, linker needs it too
        add_cxxflags("-fopt-info-vec-optimized", "-fopt-info-vec-missed")
        add_ldflags("-fopt-info-vec-optimized", "-fopt-info-vec-missed", {force = true})
    end
