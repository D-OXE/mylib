{
    depfiles = "logger.o: src/logger.cpp src/../include/logger.h\
",
    files = {
        "src/logger.cpp"
    },
    depfiles_format = "gcc",
    values = {
        "/usr/sbin/g++",
        {
            "-m64"
        }
    }
}