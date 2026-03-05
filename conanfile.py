from conan import ConanFile
from conan.tools.cmake import cmake_layout


class GaijinConan(ConanFile):
    name = "Gaijin"
    version = "1.0"
    generators = ("CMakeToolchain", "CMakeDeps")
    settings = "os", "compiler", "build_type", "arch"

    def requirements(self):
        self.requires("boost/1.84.0")
        self.requires("protobuf/5.27.0")
        pass

    def build_requirements(self):
        self.tool_requires("cmake/[>=3.23]")

    def layout(self):
        cmake_layout(self)
        self.folders.generators = "build/generators"
        self.folders.build = "build"

    def configure(self):
        self.options["boost/*"].shared = False
        self.options["boost/*"].without_python = True
        self.options["boost/*"].without_test = True
        self.options["boost/*"].without_mpi = True
        self.options["boost/*"].without_graph = True
        self.options["boost/*"].without_wave = True
        self.options["boost/*"].without_locale = True
        self.options["boost/*"].without_log = True
        self.options["boost/*"].without_regex = True
        self.options["boost/*"].without_iostreams = True
        self.options["protobuf/*"].with_zlib=False
        self.options["protobuf/*"].with_rtti=False
        self.options["protobuf/*"].lite=False
        self.options["protobuf/*"].upb=False
        self.options["protobuf/*"].debug_suffix=False