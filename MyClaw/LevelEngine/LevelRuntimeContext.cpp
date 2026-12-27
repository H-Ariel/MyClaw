#include "LevelRuntimeContext.h"


LevelRuntimeContext& LevelRuntimeContext::current()
{
	static LevelRuntimeContext context;
	return context;
}
