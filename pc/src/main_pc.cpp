#include "m_Do/m_Do_main.h"

void RunGame(int argc, const char* argv[]) {
    tp_main(argc,argv);
}

int main(int argc, const char* argv[]) {



    RunGame(argc,argv);

    #ifdef _WIN32
    ExitProcess(0);
    #else
    _Exit(0);
    #endif
}

#ifdef _WIN32
int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow) {
    return main(__argc, __argv);
}
#endif
