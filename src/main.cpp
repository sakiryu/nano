#include "application.h"

int main(int argc, char* argv[])
{
#if defined(_DEBUG)
	AllocConsole();
	freopen("CONOUT$", "w", stdout);
#endif

	Application app{ argc, argv };
	return app.main();
}
