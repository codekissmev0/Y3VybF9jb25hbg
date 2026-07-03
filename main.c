#include <curl/curl.h>
#include <stdio.h>

/*
 * Conan 包管理示例：用 libcurl 抓取一个 URL 的内容，写入 ./curl-conan-test.txt。
 * 对照 curl_demo/main.c —— 代码几乎一模一样：那个链接「源码自编译」的 libcurl，
 * 这个链接「conan 从 conancenter 拉取」的 libcurl。消费侧零差异，差异只在库怎么来。
 *
 * 仅有的改动：输出文件名 curl-test.txt → curl-conan-test.txt，避免与 curl_demo 混淆。
 */

static FILE *out;

/* libcurl 每收到一块数据就回调这里：把它写进文件 */
static size_t write_cb(void *ptr, size_t size, size_t nmemb, void *stream)
{
    (void)stream;
    return fwrite(ptr, size, nmemb, out);
}

int main(void)
{
    out = fopen("curl-conan-test.txt", "wb");
    if (!out) {
        fprintf(stderr, "无法创建 curl-conan-test.txt\n");
        return 1;
    }

    curl_global_init(CURL_GLOBAL_DEFAULT);
    CURL *curl = curl_easy_init();
    if (curl) {
        curl_easy_setopt(curl, CURLOPT_URL, "https://example.com");
        curl_easy_setopt(curl, CURLOPT_FOLLOWLOCATION, 1L);   /* 跟随 3xx 跳转 */
        curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, write_cb);

        /*
         * Conan 拉的 libcurl 走 OpenSSL 后端，且没把 CA 路径烤进二进制。
         * OpenSSL 不像 Schannel 那样自动吃 Windows 证书库——它必须有一个 cacert.pem，
         * 并由我们显式指定路径，否则证书校验无信任根可用 → CURLE_PEER_CERTIFICATE。
         * cacert.pem 已放在源码根目录，其绝对路径由 CMakeLists.txt 通过 target_compile_definitions
         * 以字符串宏 CA_BUNDLE_PATH 传入——源码里不写死路径，且与运行时工作目录无关。
         */
        // curl_easy_setopt(curl, CURLOPT_CAINFO, "C:/Users/x/.conan2/p/b/libcuf28c7f4419f23/p/res/cacert.pem");
        curl_easy_setopt(curl, CURLOPT_CAINFO, CA_BUNDLE_PATH);


        CURLcode res = curl_easy_perform(curl);
        if (res != CURLE_OK) {
            fprintf(stderr, "curl 请求失败: %s\n", curl_easy_strerror(res));
        } else {
            long code = 0;
            curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &code);
            printf("抓取完成，HTTP 状态码 = %ld，内容写入 curl-conan-test.txt\n", code);
        }
        curl_easy_cleanup(curl);
    }

    fclose(out);
    curl_global_cleanup();
    return 0;
}
