#pragma once

#include "propagator/structs.h"

namespace Propagator{
bool load_config(Config *config, const char *config_path);

bool load_config_default(Config *config);

bool initialize(Models *models, Fields *fields, CPML *cpml, Source *srcs, Receiver *recvs, Config *config);

bool save_gather(const char *filename, Receiver *receiver, Config *config);

bool finalize(Models *models, Fields *fields, CPML *cpml, Source *srcs, Receiver *recvs, Config *config);

bool propagate(Models *models, Fields *fields, CPML *cpml, Source *sources, Receiver *receivers, Config *config);
}
