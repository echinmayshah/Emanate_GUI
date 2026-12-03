#include <stdio.h>
#include <unistd.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <stdarg.h>
#include <pthread.h>
#include "TJ_Host_App.h"
#include "TJ_Host_CLIHandler.h"
#include "TJ_Host_DebugLogHandler.h"

#define CLI_PRINT_BUF_SIZE	2048

long int g_progress_max_time = 0;
char g_exit_progress_bar_thread = FALSE;

int g_calloc_required = 0;

char *buffer = NULL;
char prefix[] = "Flashing: [";
char suffix[] = "]";
const size_t prefix_length = sizeof(prefix) - 1;
const size_t suffix_length = sizeof(suffix) - 1;

int CLIRequest(char *req_str, char *res_str, size_t size) {
	int ret = CL_FAILURE;
	if (req_str != NULL) {
		FILE *p = NULL;
		char line[2048] = {0};
		int count = 0;
		p = popen(req_str, "r"); /* Unix */
		if (p == NULL) {
			printf("unable to open process \r\n");
		} else {
			if ((res_str != NULL) && (size != 0)) {
				while (fgets(line, sizeof(line), p) != NULL) {
					strcat(res_str, line);
					//printf("L: %s\n", line);
					AppendToDebugLogFile(LOG_SOURCE_HOST_CLI, line);
					count++;
				}
				res_str[strlen(res_str) - 1] = '\0';
			}
			pclose(p);

			if (count == 0) {
				ret = CL_NORESPONSE;
			} else {
				ret = CL_SUCCESS;
			}
		}
	}
	return ret;
}

void CLIPrint(int print_type, const char *fmt, ...) {
        char buffer[CLI_PRINT_BUF_SIZE] = {0};
        va_list args;

	va_start(args, fmt);
        vsprintf(&buffer[strlen(buffer)], fmt, args);
        va_end(args);

	switch (print_type) {
		case ERROR:
				//printf in Red
				printf("\033[0;31m");
				printf("%s", buffer);
				printf("\033[0m");
				break;

		case ERROR_BOLD:
				//printf in Red Bold
				printf("\033[1;31m");
				printf("%s", buffer);
				printf("\033[0m");
				break;

		case WARNING:
				//printf in Yellow
				printf("\033[0;33m");
				printf("%s", buffer);
				printf("\033[0m");
				break;

		case WARNING_BOLD:
				//printf in Yellow Bold
				printf("\033[1;33m");
				printf("%s", buffer);
				printf("\033[0m");
				break;

		case DEBUG:
				//printf in Black
				printf("\033[0;30m");
				printf("%s", buffer);
				printf("\033[0m");
				break;

		case DEBUG_BOLD:
				//printf in Black Bold
				printf("\033[1;30m");
				printf("%s", buffer);
				printf("\033[0m");
				break;

		case INFO:
				//printf in Blue
				printf("\033[0;34m");
				printf("%s", buffer);
				printf("\033[0m");
				break;

		case INFO_BOLD:
				//printf in Blue Bold
				printf("\033[1;34m");
				printf("%s", buffer);
				printf("\033[0m");
				break;

		case INPUT:
				//printf in Green
				printf("\033[0;32m");
				printf("%s", buffer);
				printf("\033[0m");
				break;

		case INPUT_BOLD:
				//printf in Green Bold
				printf("\033[1;32m");
				printf("%s", buffer);
				printf("\033[0m");
				break;

		default:
				printf("%s", buffer);
				break;

	}

	AppendToDebugLogFile(LOG_SOURCE_HOST_CLI, buffer);
}

void SetProgressBarTotalTime(long progress_max_time)
{
	g_progress_max_time = progress_max_time;
}

void PrintProgress(size_t count, size_t max)
{
        size_t i = 0;
        //int num = 0;

        if (g_calloc_required == 0) { 
                buffer = calloc(max + prefix_length + suffix_length + 1, 1);
                g_calloc_required = 1;
        }

        strcpy(buffer, prefix);
        for (; i < max; ++i)
        {
                buffer[prefix_length + i] = i < count ? '#' : ' ';
                //if (i < count)
                //        num = i;
        }

        strcpy(&buffer[prefix_length + i], suffix);
        printf("\b%c[2K\r%s %d%%", 27, buffer, (int)(((float)count/i)*100));
        //printf("%c", buffer[prefix_length + num]);
        fflush(stdout);
}

void *DisplayProgressBar(void)
{
        int secs;
        int Possible_Bar = 60;
        int num_secs = 1;
	g_calloc_required = 0;
	g_exit_progress_bar_thread = FALSE;

        //printf("%s\n", "           0%-----------25%-----------50%-----------75%------------100%");

	printf("\n");
        secs = ((g_progress_max_time/Possible_Bar) + 1);
        PrintProgress(0, Possible_Bar);
        printf("\b%c[2K\r%s", 27, prefix);

        for (; num_secs <= (g_progress_max_time %Possible_Bar); ++num_secs)
        {
		if (g_exit_progress_bar_thread) {
			g_exit_progress_bar_thread = FALSE;
			goto PROGRESS_BAR_EXIT;
		}
                sleep(secs);
                PrintProgress(num_secs, Possible_Bar);
        }

        secs = (g_progress_max_time/Possible_Bar);
        for (; num_secs <= Possible_Bar; ++num_secs)
        {
		if (g_exit_progress_bar_thread) {
			g_exit_progress_bar_thread = FALSE;
			goto PROGRESS_BAR_EXIT;
		}
                sleep(secs);
                PrintProgress(num_secs, Possible_Bar);
        }

        printf("\n");

PROGRESS_BAR_EXIT:
	free(buffer);
	buffer = NULL;
	pthread_exit(NULL);
}
