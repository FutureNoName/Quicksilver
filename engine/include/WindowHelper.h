//
// Created by futurenn on 19.12.26.
//

#ifndef QUICKSILVER_WINDOWHELPER_H
#define QUICKSILVER_WINDOWHELPER_H
#include <cstddef>

#endif //QUICKSILVER_WINDOWHELPER_H

class WindowHelper {
    public:
        static void randname(char *buf);
        static int create_shm_file();
        static int allocate_shm_file(std::size_t size);
};
