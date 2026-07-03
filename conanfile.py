# This file is managed by Conan, contents will be overwritten.
# To keep your changes, remove these comment lines, but the plugin won't be able to modify your requirements

from conan import ConanFile
from conan.tools.cmake import cmake_layout, CMakeToolchain

class ConanApplication(ConanFile):
    package_type = "application"
    settings = "os", "compiler", "build_type", "arch"
    generators = "CMakeDeps"

    def configure(self):
        # libcurl 默认走 OpenSSL 后端，在 Windows 上没烤 CA 路径、需额外喂 cacert.pem。
        # 换成 Schannel（Windows 原生 TLS）后直接吃系统证书库，main.c 无需任何 CA 处理。
        self.options["libcurl"].with_ssl = "schannel"

    def layout(self):
        cmake_layout(self)

    def generate(self):
        tc = CMakeToolchain(self)
        tc.user_presets_path = False
        tc.generate()

    def requirements(self):
        requirements = self.conan_data.get('requirements', [])
        for requirement in requirements:
            self.requires(requirement)