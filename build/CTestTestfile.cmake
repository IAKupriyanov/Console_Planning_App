# CMake generated Testfile for 
# Source directory: C:/Project_jira
# Build directory: C:/Project_jira/build
# 
# This file includes the relevant testing commands required for 
# testing this directory and lists subdirectories to be tested as well.
add_test([=[AllUnitTests]=] "C:/Project_jira/build/unit_tests.exe")
set_tests_properties([=[AllUnitTests]=] PROPERTIES  _BACKTRACE_TRIPLES "C:/Project_jira/CMakeLists.txt;41;add_test;C:/Project_jira/CMakeLists.txt;0;")
subdirs("_deps/doctest-build")
