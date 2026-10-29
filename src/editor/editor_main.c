#include "editor/editor_main.h"
#include "editor/editor_app.h"

int editor_main(int argc, char **argv)
{
    return editor_app_main(argc, argv);
}

#ifndef ENGINE_TEST_RUNNER
int main(int argc, char **argv)
{
    return editor_main(argc, argv);
}
#endif
