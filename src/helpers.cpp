#include "helpers.hpp"
#include "constants.h"


void print_config(Config *config){
	std::cout << "\ncols: " << config->cols \
	<< ", rows: " << config->rows \
	<< ", dx: " << config->dx \
	<< ", dz: " << config->dz\
	<< ", dt: " << config->dt \
	<< ", timesamples: " << config->timesamples \
	<< ", freq: " << config->freq \
	<< ", r: " << config->r \
	<< ", cpml_width: " << config->cpml_width \
	<< ", max_vel: " << config->max_vel \
	<< ", n_sources: " << config->n_sources \
	<< ", n_receivers: " << config->n_receivers \
	<< ", velocity path: " << config->velocity_file \
	<< ", density path: " << config->density_file << std::endl;
}

bool init_config_default(Config *config){
	config->rows = 256;
	config->cols = 256;
	config->timesamples = 3000;
	config->dt = 1e-3;
	config->dx = 12.5;
	config->dz = 12.5;

	config->freq = 3.0;
	config->r = 1e-4;
	config->cpml_width = 20;
	config->max_vel = 3000;

	config->n_sources = 1;

	config->velocity_file = (char *)"default";
	config->density_file = (char *)"default";
	
	return true;
}

bool init_models(Models *models, Config *config){

	models->h_velocity = (real_t *)calloc(config->cols*config->rows, sizeof(real_t));
	if(models->h_velocity == NULL){
		std::cout << "Could not allocate models->h_velocity\n";
		return false;
	}
	models->h_density = (real_t *)calloc(config->cols*config->rows, sizeof(real_t));
	if(models->h_density == NULL){
		free(models->h_velocity);
		std::cout << "Could not allocate models->h_density\n";
		return false;
	}

	cudaMalloc((void **)&models->d_velocity, config->rows*config->cols*sizeof(real_t));
	CUDA_CHECK_CALL(cudaGetLastError());
	cudaMalloc((void **)&models->d_density, config->rows*config->cols*sizeof(real_t));
	CUDA_CHECK_CALL(cudaGetLastError());

	cudaMemset(models->d_velocity, 0x00, config->rows*config->cols*sizeof(real_t));
	CUDA_CHECK_CALL(cudaGetLastError());
	cudaMemset(models->d_density, 0x00, config->rows*config->cols*sizeof(real_t));
	CUDA_CHECK_CALL(cudaGetLastError());
	return true;
}

bool init_fields(Fields *fields, Config *config){
	cudaMalloc((void **)&fields->p, config->rows*config->cols*sizeof(real_t));
	CUDA_CHECK_CALL(cudaGetLastError());
	cudaMalloc((void **)&fields->vel_x, config->rows*config->cols*sizeof(real_t));
	CUDA_CHECK_CALL(cudaGetLastError());
	cudaMalloc((void **)&fields->vel_z, config->rows*config->cols*sizeof(real_t));
	CUDA_CHECK_CALL(cudaGetLastError());
	cudaMalloc((void **)&fields->psi_x, config->rows*config->cols*sizeof(real_t));
	CUDA_CHECK_CALL(cudaGetLastError());
	cudaMalloc((void **)&fields->psi_z, config->rows*config->cols*sizeof(real_t));
	CUDA_CHECK_CALL(cudaGetLastError());
	cudaMalloc((void **)&fields->psi_vel_x, config->rows*config->cols*sizeof(real_t));
	CUDA_CHECK_CALL(cudaGetLastError());
	cudaMalloc((void **)&fields->psi_vel_z, config->rows*config->cols*sizeof(real_t));
	CUDA_CHECK_CALL(cudaGetLastError());

	
	cudaMemset(fields->p, 0x00, config->rows*config->cols*sizeof(real_t));
	CUDA_CHECK_CALL(cudaGetLastError());
	cudaMemset(fields->vel_x, 0x00, config->rows*config->cols*sizeof(real_t));
	CUDA_CHECK_CALL(cudaGetLastError());
	cudaMemset(fields->vel_z, 0x00, config->rows*config->cols*sizeof(real_t));
	CUDA_CHECK_CALL(cudaGetLastError());
	cudaMemset(fields->psi_x, 0x00, config->rows*config->cols*sizeof(real_t));
	CUDA_CHECK_CALL(cudaGetLastError());
	cudaMemset(fields->psi_z, 0x00, config->rows*config->cols*sizeof(real_t));
	CUDA_CHECK_CALL(cudaGetLastError());
	cudaMemset(fields->psi_vel_x, 0x00, config->rows*config->cols*sizeof(real_t));
	CUDA_CHECK_CALL(cudaGetLastError());
	cudaMemset(fields->psi_vel_z, 0x00, config->rows*config->cols*sizeof(real_t));
	CUDA_CHECK_CALL(cudaGetLastError());
	return true;
}

bool init_cpml(CPML *cpml, Config *config){
	cudaMalloc((void **)&cpml->ax, config->cols*sizeof(real_t));
	CUDA_CHECK_CALL(cudaGetLastError());
	cudaMalloc((void **)&cpml->bx, config->cols*sizeof(real_t));
	CUDA_CHECK_CALL(cudaGetLastError());
	cudaMalloc((void **)&cpml->az, config->rows*sizeof(real_t));
	CUDA_CHECK_CALL(cudaGetLastError());
	cudaMalloc((void **)&cpml->bz, config->rows*sizeof(real_t));
	CUDA_CHECK_CALL(cudaGetLastError());

	cudaMemset(cpml->ax, 0x00, config->cols*sizeof(real_t));
	CUDA_CHECK_CALL(cudaGetLastError());
	cudaMemset(cpml->bx, 0x00, config->cols*sizeof(real_t));
	CUDA_CHECK_CALL(cudaGetLastError());
	cudaMemset(cpml->az, 0x00, config->rows*sizeof(real_t));
	CUDA_CHECK_CALL(cudaGetLastError());
	cudaMemset(cpml->bz, 0x00, config->rows*sizeof(real_t));
	CUDA_CHECK_CALL(cudaGetLastError());
	return true;
}

bool init_source(Source *source, Config *config){
	source->pos = (integer_t *)calloc(2*config->n_sources, sizeof(integer_t));
	if(source->pos == NULL){
		std::cout << "Failed to allocate source->pos\n";
		return false;
	}
	source->wavelet = (real_t *)calloc(config->timesamples, sizeof(real_t));
	if(source->wavelet == NULL){
		std::cout << "Failed to allocate source->wavelete\n";
		return false;
	}
	return true;

}


bool init_receiver(Receiver *receiver, Config *config){

	receiver->h_pos = (integer_t *)calloc(2*config->n_receivers, sizeof(integer_t));
	if(receiver->h_pos == NULL){
		std::cout << "Failed to allocate receiver->h_pos\n";
		return false;
	}
	receiver->h_gather = (real_t *)calloc(config->timesamples*config->n_receivers, sizeof(real_t));
	if(receiver->h_gather == NULL){
		free(receiver->h_pos);
		std::cout << "Failed to allocate receiver->h_gather\n";
		return false;
	}

	cudaMalloc((void **)&receiver->d_pos, 2*config->n_receivers*sizeof(integer_t));
	CUDA_CHECK_CALL(cudaGetLastError());
	cudaMalloc((void **)&receiver->d_gather, config->timesamples*config->n_receivers*sizeof(real_t));
	CUDA_CHECK_CALL(cudaGetLastError());

	return true;
}

void clean_models(Models *models){
	std::cout << "Cleaning models\n";

	free(models->h_velocity);
	free(models->h_density);
	cudaFree(models->d_velocity);
	cudaFree(models->d_density);
}

void clean_fields(Fields *fields){
	std::cout << "Cleaning fields\n";

	cudaFree(fields->p);
	cudaFree(fields->vel_x);
	cudaFree(fields->vel_z);
	cudaFree(fields->psi_x);
	cudaFree(fields->psi_z);
	cudaFree(fields->psi_vel_x);
	cudaFree(fields->psi_vel_z);
}

void clean_cpml(CPML *cpml){
	std::cout << "Cleaning cpml\n";

	cudaFree(cpml->ax);
	cudaFree(cpml->bx);
	cudaFree(cpml->az);
	cudaFree(cpml->bz);
}

void clean_source(Source *source){
	std::cout << "Cleaning source\n";

	free(source->wavelet);
	free(source->pos);
}

void clean_receiver(Receiver *receiver){
	std::cout << "Cleaning receiver\n";

	free(receiver->h_pos);
	free(receiver->h_gather);

	cudaFree(receiver->d_pos);
	cudaFree(receiver->d_gather);
}

bool set_receivers_default(Receiver *receiver, Config *config){

	for(int x=0;x<config->n_receivers;x++){
		receiver->h_pos[x] = x + config->cpml_width;
		receiver->h_pos[x+config->n_receivers] = config->cpml_width + 4;
	}

	cudaMemcpy(receiver->d_pos,receiver->h_pos,2*config->n_receivers*sizeof(integer_t),cudaMemcpyHostToDevice);
	CUDA_CHECK_CALL(cudaGetLastError());

	return true;
}

bool set_source_default(Source *source, Config *config){

	source->pos[0] = config->cols / 2;
	source->pos[1] = config->cpml_width + 4;

	real_t t_shifted = 2.0 / config->freq;
	for(int t=0;t<config->timesamples;t++){
		real_t t_current = t * config->dt - 1;
		real_t alpha = PI * PI * config->freq * config->freq * t_current* t_current;
		source->wavelet[t] = (1 - 2 * alpha) * exp(-alpha);
	}

	return true;
}

bool set_models_default(Models *models, Config *config){
	//fallback to default water model.
	for(integer_t c=0;c<config->rows*config->cols;c++){
		models->h_velocity[c] = 1500.0;
		models->h_density[c] = 1000.0;
	}

	cudaMemcpy(models->d_velocity, models->h_velocity, config->rows*config->cols*sizeof(real_t), cudaMemcpyHostToDevice);
	CUDA_CHECK_CALL(cudaGetLastError());
	cudaMemcpy(models->d_density, models->h_density, config->rows*config->cols*sizeof(real_t), cudaMemcpyHostToDevice);
	CUDA_CHECK_CALL(cudaGetLastError());

	std::cout << "Models set to default water...\n";
	return true;
}

bool set_source(Source *source, Config *config){
	bool loaded_wavelet = load_binary_generic((const char *)config->source_file, source->wavelet, config->timesamples);
	if(!loaded_wavelet){
		return false;
	}
	bool loaded_src_pos = load_binary_generic((const char *)config->srcs_positions_file, source->pos, 2*config->n_sources);
	if(!loaded_src_pos){
		return false;
	}

	return true;
}

bool set_receivers(Receiver *receivers, Config *config){
	bool loaded_recvs = load_binary_generic((const char *)config->recvs_positions_file, receivers->h_pos, 2*config->n_receivers);
	if(!loaded_recvs){
		return false;
	}
	cudaMemcpy(receivers->d_pos, receivers->h_pos, 2*config->n_receivers*sizeof(integer_t), cudaMemcpyHostToDevice);
	CUDA_CHECK_CALL(cudaGetLastError());
	return true;
}

bool set_models(Models *models, Config *config){

	print_config(config);
	bool loaded_vel = load_binary_generic((const char *)config->velocity_file, models->h_velocity, config->cols*config->rows);
	bool loaded_den = load_binary_generic((const char *)config->density_file, models->h_density, config->cols*config->rows);

	if(!loaded_vel){
		std::cout << "Could not load the velocity model " << config->velocity_file << "\n";
		return false;
	}
	else if(!loaded_den){
		std::cout << "Could not load the density model " << config->density_file<< "\n";
		return false;
	}

	cudaMemcpy(models->d_velocity, models->h_velocity, config->rows*config->cols*sizeof(real_t), cudaMemcpyHostToDevice);
	CUDA_CHECK_CALL(cudaGetLastError());
	cudaMemcpy(models->d_density, models->h_density, config->rows*config->cols*sizeof(real_t), cudaMemcpyHostToDevice);
	CUDA_CHECK_CALL(cudaGetLastError());

	std::cout << "Models set correctly\n";
	return true;
}
