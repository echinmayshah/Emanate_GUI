#ifndef CLIHANDLER_H
#define CLIHANDLER_H

#include <sys/types.h>

enum {
	CL_FAILURE,
	CL_SUCCESS,
	CL_NORESPONSE,
};

enum {
	ERROR,
	WARNING,
	DEBUG,
	INFO,
	INPUT,
	ERROR_BOLD,
	WARNING_BOLD,
	DEBUG_BOLD,
	INFO_BOLD,
	INPUT_BOLD,
};

int CLIRequest(char *req_str, char *res_str, size_t size);
void CLIPrint(int print_type, const char *fmt, ...);
void SetProgressBarTotalTime(long progress_max_time);
void *DisplayProgressBar(void);

#endif //CLIHANDLER_H

