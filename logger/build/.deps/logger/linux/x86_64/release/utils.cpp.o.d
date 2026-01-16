{
    files = {
        "utils.cpp"
    },
    depfiles_format = "gcc",
    values = {
        "/usr/sbin/g++",
        {
            "-m64"
        }
    },
    depfiles = "utils.o: utils.cpp utils.h include/logger.h\
"
}