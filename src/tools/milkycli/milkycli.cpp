#include <WAVExporter.h>
#include <CLIParser.h>
#include "MilkyCatVersion.h"
#include <cstdio>
#include <cstring>

int main(int argc, const char* argv[])
{
	if (argc == 2 && std::strcmp(argv[1], "--version") == 0)
	{
		std::printf("MilkyCat %s (Build %d)\n", MILKYCAT_VERSION_STRING, MILKYCAT_BUILD_NUMBER);
		return 0;
	}

	static CLIParser parser(argc, argv);
	auto exporter = WAVExporter::createFromParser(parser);

	if (exporter->hasParseError() || exporter->hasArgumentError()) {
		parser.printUsage();
		fprintf(stderr, "Error: %s\n", exporter->getErrorMessage());
		return 1;
	}

	if (exporter->performExport() != 0) {
		fprintf(stderr, "Error: %s\n", exporter->getErrorMessage());
		return 1;
	}

	return 0;
}