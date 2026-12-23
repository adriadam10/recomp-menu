# Write a file's bytes as a C++ array: cmake -DFILE=in.ttf -DNAME=symbol -DOUT=out.cpp -P embed.cmake
file(READ "${FILE}" hex HEX)
string(REGEX REPLACE "(................................)" "\\1\n" hex "${hex}")
string(REGEX REPLACE "([0-9a-f][0-9a-f])" "0x\\1," hex "${hex}")
file(WRITE "${OUT}" "#include <cstddef>\nextern const unsigned char ${NAME}[];\nextern const size_t ${NAME}_size;\n"
     "const unsigned char ${NAME}[] = {\n${hex}};\nconst size_t ${NAME}_size = sizeof ${NAME};\n")
