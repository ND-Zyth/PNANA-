# FindTreeSitterLanguages.cmake
# 查找 Tree-sitter 语言库的 CMake 模块
#
# 此模块查找常用的 Tree-sitter 语言库
# 如果某个语言库未找到，对应的语言将使用原生语法高亮器
#
# 使用方式:
#   include(FindTreeSitterLanguages)
#
# 定义变量:
#   对于每个语言，定义以下变量:
#   TreeSitter_<LANG>_FOUND     - 如果找到语言库则为 TRUE
#   TreeSitter_<LANG>_LIBRARY   - 库文件路径
#
# 支持的语言:
#   CPP, C, PYTHON, JAVASCRIPT, TYPESCRIPT, JSON, MARKDOWN, BASH, RUST, GO, JAVA,
#   CMAKE, TCL, FORTRAN, HASKELL, LUA, HTML, CSS, PHP, RUBY, SQL, YAML, TOML

# 查找函数
function(find_tree_sitter_language lang_name lib_names display_name)
    find_library(TreeSitter_${lang_name}_LIBRARY
        NAMES ${lib_names}
        PATHS
            /usr/lib
            /usr/local/lib
            /usr/lib/x86_64-linux-gnu
            /opt/local/lib
            ${CMAKE_SOURCE_DIR}/third-party
            ~/.local/lib
            ${CMAKE_INSTALL_PREFIX}/lib
            # 添加自定义树形语言库路径
            ${CMAKE_SOURCE_DIR}/third-party/tree-sitter-languages
            /usr/local/lib/tree-sitter
            /usr/lib/tree-sitter
        PATH_SUFFIXES
            lib
            lib64
            tree-sitter
            tree-sitter/languages
    )
    
    if(TreeSitter_${lang_name}_LIBRARY)
        set(TreeSitter_${lang_name}_FOUND TRUE PARENT_SCOPE)
        set(TreeSitter_${lang_name}_LIBRARY ${TreeSitter_${lang_name}_LIBRARY} PARENT_SCOPE)
        if(NOT TreeSitterLanguages_FIND_QUIETLY)
            message(STATUS "  ✓ Found Tree-sitter ${display_name} language library: ${TreeSitter_${lang_name}_LIBRARY}")
        endif()
    else()
        set(TreeSitter_${lang_name}_FOUND FALSE PARENT_SCOPE)
        if(NOT TreeSitterLanguages_FIND_QUIETLY)
            message(STATUS "  ✗ Tree-sitter ${display_name} language library not found")
        endif()
    endif()
endfunction()

# 自动检测并链接所有可用的 Tree-sitter 语言库
function(auto_detect_tree_sitter_languages)
    # 定义支持的语言列表
    # 重要：HTML 必须在 Markdown 之前定义，因为 markdown 依赖于 html
    set(TS_LANGUAGES
        "CPP;tree-sitter-cpp;libtree-sitter-cpp;C++"
        "C;tree-sitter-c;libtree-sitter-c;C"
        "PYTHON;tree-sitter-python;libtree-sitter-python;Python"
        "JAVASCRIPT;tree-sitter-javascript;libtree-sitter-javascript;JavaScript"
        "TYPESCRIPT;tree-sitter-typescript;libtree-sitter-typescript;TypeScript"
        "JSON;tree-sitter-json;libtree-sitter-json;JSON"
        "HTML;tree-sitter-html;libtree-sitter-html;HTML"
        "MARKDOWN;tree-sitter-markdown;libtree-sitter-markdown;Markdown"
        "BASH;tree-sitter-bash;libtree-sitter-bash;Bash"
        "RUST;tree-sitter-rust;libtree-sitter-rust;Rust"
        "GO;tree-sitter-go;libtree-sitter-go;Go"
        "JAVA;tree-sitter-java;libtree-sitter-java;Java"
        "CMAKE;tree-sitter-cmake;libtree-sitter-cmake;CMake"
        "TCL;tree-sitter-tcl;libtree-sitter-tcl;TCL"
        "FORTRAN;tree-sitter-fortran;libtree-sitter-fortran;Fortran"
        "HASKELL;tree-sitter-haskell;libtree-sitter-haskell;Haskell"
        "LUA;tree-sitter-lua;libtree-sitter-lua;Lua"
        "CSS;tree-sitter-css;libtree-sitter-css;CSS"
        "PHP;tree-sitter-php;libtree-sitter-php;PHP"
        "RUBY;tree-sitter-ruby;libtree-sitter-ruby;Ruby"
        "SQL;tree-sitter-sql;libtree-sitter-sql;SQL"
        "YAML;tree-sitter-yaml;libtree-sitter-yaml;YAML"
        "TOML;tree-sitter-toml;libtree-sitter-toml;TOML"
    )
    
    # 遍历语言列表并查找每个语言
    foreach(lang_entry ${TS_LANGUAGES})
        # 分割语言配置
        string(REPLACE ";" ";" lang_parts "${lang_entry}")
        list(LENGTH lang_parts parts_count)
        if(parts_count GREATER_EQUAL 4)
            list(GET lang_parts 0 lang_name)
            list(GET lang_parts 1 lib_name1)
            list(GET lang_parts 2 lib_name2)
            list(GET lang_parts 3 display_name)
            
            find_tree_sitter_language(${lang_name} "${lib_name1};${lib_name2}" "${display_name}")
        endif()
    endforeach()
endfunction()

# 查找各个语言库
if(NOT TreeSitterLanguages_FIND_QUIETLY)
    message(STATUS "Searching for Tree-sitter language libraries...")
endif()

# 自动检测所有支持的语言
auto_detect_tree_sitter_languages()

# 标记为高级变量
mark_as_advanced(
    TreeSitter_CPP_LIBRARY
    TreeSitter_C_LIBRARY
    TreeSitter_PYTHON_LIBRARY
    TreeSitter_JAVASCRIPT_LIBRARY
    TreeSitter_TYPESCRIPT_LIBRARY
    TreeSitter_JSON_LIBRARY
    TreeSitter_MARKDOWN_LIBRARY
    TreeSitter_BASH_LIBRARY
    TreeSitter_RUST_LIBRARY
    TreeSitter_GO_LIBRARY
    TreeSitter_JAVA_LIBRARY
    TreeSitter_CMAKE_LIBRARY
    TreeSitter_TCL_LIBRARY
    TreeSitter_FORTRAN_LIBRARY
    TreeSitter_HASKELL_LIBRARY
    TreeSitter_LUA_LIBRARY
    TreeSitter_HTML_LIBRARY
    TreeSitter_CSS_LIBRARY
    TreeSitter_PHP_LIBRARY
    TreeSitter_RUBY_LIBRARY
    TreeSitter_SQL_LIBRARY
    TreeSitter_YAML_LIBRARY
    TreeSitter_TOML_LIBRARY
)

# 配置自动安装脚本，用于自动下载和编译缺失的语言库
configure_file(
    "${CMAKE_CURRENT_LIST_DIR}/install_tree_sitter_languages.sh.in"
    "${CMAKE_BINARY_DIR}/install_tree_sitter_languages.sh"
    @ONLY
)

