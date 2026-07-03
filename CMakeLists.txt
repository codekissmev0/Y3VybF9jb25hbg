# 独立 project：不被顶层 core/CMakeLists.txt 的 add_subdirectory 集成。
# 原因：conan 的 CMakeToolchain 是进程级全局的，若融进顶层会把 src/hello、curl_demo
#       一起拖到 MSVC，链不上它们各自 gcc 编的库。所以这里独立成 project，conan/MSVC
#       只在本目录生效，主项目零影响。
#
# conan 只要求 cmake ≥3.15；这里用 3.15（而非追顶层 4.3），体现 conan 集成的最低门槛。
cmake_minimum_required(VERSION 3.15)
project(curl_conan C)

# conan install 已在 build/ 生成 CURL-config.cmake；find_package 走 Config 模式命中它。
# 对比 curl_demo 的 find_package(CURL)（Module→Config 退回）；这里显式 CONFIG。
find_package(CURL REQUIRED)

add_executable(curl_conan main.c)
# CURL::libcurl 由 conan 的 CMakeDeps 提供 —— 与 curl_demo 源码自编译版的 target 名完全一致。
# 同一个消费写法，库来源不同（包管理器 vs 源码自编译），这正是本 demo 的对照意义。
target_link_libraries(curl_conan PRIVATE CURL::libcurl)

# cacert.pem 放在源码根目录（OpenSSL 后端验证证书需要它，见 main.c 的 CURLOPT_CAINFO）。
# 用 target_compile_definitions 把它的【绝对路径】作为字符串宏 CA_BUNDLE_PATH 传给代码——
# 源码里不写死任何路径，且无论 exe 在哪个工作目录运行都能定位到。
target_compile_definitions(curl_conan PRIVATE CA_BUNDLE_PATH="${CMAKE_CURRENT_SOURCE_DIR}/cacert.pem")

# MSVC 默认按系统 codepage（中文 Windows 是 GBK/936）解析源码 → UTF-8 中文注释触发 C4819 警告。
# /utf-8 让 cl.exe 把源码与执行字符集都当 UTF-8，消除该警告。（控制台显示中文还需 chcp 65001。）
if(MSVC)
    target_compile_options(curl_conan PRIVATE /utf-8)
endif()
