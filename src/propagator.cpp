/*
 * 2D implementation of the acoustic wave equation with variable density
 * Hopefully gets to a mature state...*/

#include <argp.h>
#include <iostream>
#include <stdarg.h>
#include <stdlib.h>
#include <string.h>

#include "constants.h"
#include "helpers.hpp"
#include "io.h"
#include "propagator/propagator.h"


bool check_line_split(char *line_split, const char *arg){
	if(line_split == NULL){
		std::cout << "Value for Argument " << arg << " not found\n";
		return false;
	}
	return true;
}

namespace Propagator{


bool load_config_default(Config *config){

	init_config_default(config);
	config->n_receivers = config->cols - 2 * config->cpml_width;
	config->default_config = true;
	config->default_source = true;
	config->default_source_pos = true;
	config->default_receiver = true;

	print_config(config);
	return true;
}

bool load_config(Config *config, const char *config_path){
	config->default_config = false;
	config->default_source = true;
	config->default_source_pos = true;
	config->default_receiver = true;

	FILE *fid = fopen(config_path, "r");
	if(!fid || fid == NULL){
		std::cout << "Could not open file for read. Provided path: " << config_path << "\n";
		std::cout << "Loading default configuration\n";
		return load_config_default(config);
	}
	char *lineptr = NULL;
	int read_bytes = 0;
	size_t size = 0;
	while((read_bytes = getline(&lineptr, &size, fid)) != -1){
		size_t lineptr_len = strlen(lineptr);
		char *lineptr_copy = (char *)malloc(lineptr_len + 1);
		memcpy(lineptr_copy, lineptr, lineptr_len+1);

		char *line_split = strtok(lineptr_copy, " ");
		if(!strcmp(line_split, "inline")){
			line_split = strtok(NULL, " ");
			if(!check_line_split(line_split, "inline")){
				return false;
			}
			config->cols = atoi(line_split);
		}
		else if(!strcmp(line_split, "depth")){
			line_split = strtok(NULL, " ");
			if(!check_line_split(line_split, "depth")){
				return false;
			}
			config->rows = atoi(line_split);
		}
		else if(!strcmp(line_split, "dx")){
			line_split = strtok(NULL, " ");
			if(!check_line_split(line_split, "dx")){
				return false;
			}
			config->dx = atof(line_split);
		}
		else if(!strcmp(line_split, "dz")){
			line_split = strtok(NULL, " ");
			if(!check_line_split(line_split, "dz")){
				return false;
			}
			config->dz = atof(line_split);
		}
		else if(!strcmp(line_split, "dt")){
			line_split = strtok(NULL, " ");
			if(!check_line_split(line_split, "dt")){
				return false;
			}
			config->dt = atof(line_split);
		}
		else if(!strcmp(line_split, "freq")){
			line_split = strtok(NULL, " ");
			if(!check_line_split(line_split, "freq")){
				return false;
			}
			config->freq = atof(line_split);
		}
		else if(!strcmp(line_split, "timesamples")){
			line_split = strtok(NULL, " ");
			if(!check_line_split(line_split, "timesamples")){
				return false;
			}
			config->timesamples = atoi(line_split);
		}
		else if(!strcmp(line_split, "cpml")){
			line_split = strtok(NULL, " ");
			if(!check_line_split(line_split, "cpml")){
				return false;
			}
			config->cpml_width = atoi(line_split);
		}
		else if(!strcmp(line_split, "max_vel")){
			line_split = strtok(NULL, " ");
			if(!check_line_split(line_split, "max_vel")){
				return false;
			}
			config->max_vel = atoi(line_split);
		}
		else if(!strcmp(line_split, "r")){
			line_split = strtok(NULL, " ");
			if(!check_line_split(line_split, "r")){
				return false;
			}
			config->r = atof(line_split);
		}
		else if(!strcmp(line_split, "n_sources")){
			line_split = strtok(NULL, " ");
			if(!check_line_split(line_split, "n_sourcesinline")){
				return false;
			}
			config->n_sources = atoi(line_split);
		}
		else if(!strcmp(line_split, "n_receivers")){
			line_split = strtok(NULL, " ");
			if(!check_line_split(line_split, "n_receivers")){
				return false;
			}
			config->n_receivers = atoi(line_split);
		}
		else if(!strcmp(line_split, "velocity_file")){
			line_split = strtok(NULL, " \t\r\n");
			if(!check_line_split(line_split, "velocity_file")){
				return false;
			}
			config->velocity_file = strdup(line_split);
		}
		else if(!strcmp(line_split, "density_file")){
			line_split = strtok(NULL, " \t\r\n");
			if(!check_line_split(line_split, "density_file")){
				return false;
			}
			config->density_file = strdup(line_split);
		}
		else if(!strcmp(line_split, "source_file")){
			line_split = strtok(NULL, " \t\r\n");
			if(!check_line_split(line_split, "source_file")){
				return false;
			}
			config->default_source = false;
			config->source_file = strdup(line_split);
		}
		else if(!strcmp(line_split, "srcs_positions_file")){
			line_split = strtok(NULL, " \t\r\n");
			if(!check_line_split(line_split, "srcs_positions_file")){
				return false;
			}
			config->default_source_pos = false;
			config->srcs_positions_file = strdup(line_split);
		}
		else if(!strcmp(line_split, "recvs_positions_file")){
			line_split = strtok(NULL, " \t\r\n");
			if(!check_line_split(line_split, "recvs_positions_file")){
				return false;
			}
			config->default_receiver = false;
			config->recvs_positions_file = strdup(line_split);
		}

		free(lineptr_copy);
	}
	fclose(fid);
	free(lineptr);
	print_config(config);
	return true;
}

bool initialize(Models *models, Fields *fields, CPML *cpml, Source *srcs, Receiver *recvs, Config *config){

	//create a lambda to handle memory deallocation per different struct type as lon as it reserved
	//memory blocks. 
	bool models_ok = false, fields_ok = false, cpml_ok = false, srcs_ok = false, recvs_ok = false;
	auto lambda_cleanup = [&](){
		if(models_ok) clean_models(models);
		if(fields_ok) clean_fields(fields);
		if(cpml_ok) clean_cpml(cpml);
		if(srcs_ok) clean_source(srcs);
		if(recvs_ok) clean_receiver(recvs);
	};
	if(!init_models(models, config)){
		std::cout << "Failed to init models\n";
		lambda_cleanup();
		return false;
	}
	models_ok = true;
	if(!init_cpml(cpml, config)){
		std::cout << "Failed to init cpml\n";
		lambda_cleanup();
		return false;
	}
	cpml_ok = true;
	if(!init_fields(fields, config)){
		std::cout << "Failed to init fields\n";
		lambda_cleanup();
		return false;
	}
	fields_ok = true;
	if(!init_source(srcs, config)){
		std::cout << "Failed to init sources\n";
		lambda_cleanup();
		return false;
	}
	srcs_ok = true;
	if(!init_receiver(recvs, config)){
		lambda_cleanup();
		std::cout << "Failed to init receivers\n";
		return false;
	}
	recvs_ok = true;

	// login to initialize default or custom  config, models, source and receivers geometry.
	if(config->default_config){
		if(!set_models_default(models, config)){
			lambda_cleanup();
			std::cout << "Failed to set default models\n";
			return false;
		}
	}
	else if(!set_models(models, config)){
		lambda_cleanup();
		std::cout << "Failed to set models\n";
		return false;
	}
	
	if(config->default_source){
		if(!set_source_default(srcs, config)){
			lambda_cleanup();
			std::cout << "Failed to set default source\n";
			return false;
		}
	}
	else if(!set_source(srcs, config)){
		lambda_cleanup();
		std::cout << "Failed to set source\n";
		return false;
	}

	if(config->default_receiver){
		if(!set_receivers_default(recvs, config)){
			lambda_cleanup();
			std::cout << "Failed to set default receiver\n";
			return false;
		}
	}
	else if(!set_receivers(recvs, config)){
		lambda_cleanup();
		std::cout << "Failed to set receivers\n";
		return false;
	}

	return true;
}

bool save_gather(const char *filename, Receiver *receiver, Config *config){
	save_binary_generic(filename, receiver->h_gather, config->timesamples*config->n_receivers);
	return true;
}

bool finalize(Models *models, Fields *fields, CPML *cpml, Source *srcs, Receiver *recvs, Config *config){
	
	std::cout <<"Finalizing...\n";
	clean_cpml(cpml);
	clean_models(models);
	clean_fields(fields);
	clean_source(srcs);
	clean_receiver(recvs);

	std::cout << "Finalize completed\n";
	return true;
}
}

