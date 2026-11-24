//! @copyright 2022-2026 All rights reserved.
//! @author Ali Ibrahim
//!
//! The whole interface between the browser and the C++ core: two functions that exchange text.

#include <string>

#include <emscripten/emscripten.h>

#include "stepgraph/Algorithms.h"

namespace
{
	std::string buffer;
}

extern "C"
{
	//! JSON list of the available algorithms.
	EMSCRIPTEN_KEEPALIVE const char* stepgraph_catalog()
	{
		buffer = stepgraph::catalogJson();
		return buffer.c_str();
	}

	//! Run a simulation described in the line-based request format and return its trace as JSON.
	EMSCRIPTEN_KEEPALIVE const char* stepgraph_run(const char* request)
	{
		buffer = stepgraph::runFromText(request ? request : "");
		return buffer.c_str();
	}
}
