#pragma once

#include <memory>

class Application
{
public:
	Application(int argc, char** argv);
	~Application();

	int main();

private:
	std::unique_ptr<class Impl> m_impl;
};
