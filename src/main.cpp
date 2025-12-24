#include "application.h"

#if defined(_WIN32)
  #include <Windows.h>
  #include <cstdio>
#endif

int main(int argc, char* argv[])
{
#if defined(_DEBUG) && defined(_WIN32)
	AllocConsole();
	freopen("CONOUT$", "w", stdout);
#endif

	Application app{ argc, argv };
	return app.main();
}
