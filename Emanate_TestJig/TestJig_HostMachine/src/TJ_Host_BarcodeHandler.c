#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>
#include <ctype.h>
#include <dirent.h>
#include <pthread.h>
#include <signal.h>
#include <sys/wait.h>
#include <linux/input.h>

#include "TJ_Host_App.h"
#include "TJ_Host_DBHandler.h"
#include "TJ_Host_CLIHandler.h"
#include "TJ_Host_BarcodeHandler.h"
#include "TJ_Host_GUIHandler.h"

#define COUNT 				1
#define BUF_SIZE			128
//#define EVIOCGNAME(len)		_IOC(_IOC_READ, 'E', 0x06, len)		/* get device name */
//#define EVIOCGPHYS(len)		_IOC(_IOC_READ, 'E', 0x07, len)		/* get physical location */
//#define EVIOCGUNIQ(lenPCBA_NumberPCBA_Number)		_IOC(_IOC_READ, 'E', 0x08, len)		/* get unique identifier */
//#define EVIOCGPROP(len)		_IOC(_IOC_READ, 'E', 0x09, len)		/* get device properties */

char key2char_map[300] = {0};

extern char g_barcode_available;
extern char g_barcode_read;
extern db_buff_t g_test_results_to_db;
extern FILE *barcode_handle;
extern char g_barcode_reader_dev_file_name[DEV_FILENAME_SIZE];

int IsBarcodeValid(const char *code)
{
	char barcode[BUF_SIZE];
	strcpy(barcode,code);

	printf("\nBarcode Read : %s, LEN : %d\n",code, (int)strlen(code));
	if (strlen(code) != SQL_DB_PCBA_NUMBER_SIZE - 1) {
		return FALSE;
	}

	while (*code != '\0') {
		if (!isalnum(*code)) {
			return FALSE;
		}
		code++;
	}

	return TRUE;
}

#ifdef DEBUG_BARCODE
void DumpEvent(struct input_event *ip)
{
	printf("type = %d, code = %d, value = %d\n", ip->type, ip->code, ip->value);
}
#endif

void InitKeymap()
{
	int i = 0;
	char code = '1';
	for (i = 2; i <= 10; i++, code++) {
		key2char_map[i] = code;
	}

	key2char_map[11] = '0';
	key2char_map[12] = '-';
	key2char_map[13] = '=';

	i = 16;
	key2char_map[i++] = 'Q';
	key2char_map[i++] = 'W';
	key2char_map[i++] = 'E';
	key2char_map[i++] = 'R';
	key2char_map[i++] = 'T';
	key2char_map[i++] = 'Y';
	key2char_map[i++] = 'U';
	key2char_map[i++] = 'I';
	key2char_map[i++] = 'O';
	key2char_map[i++] = 'P';

	i = 30;
	key2char_map[i++] = 'A';
	key2char_map[i++] = 'S';
	key2char_map[i++] = 'D';
	key2char_map[i++] = 'F';
	key2char_map[i++] = 'G';
	key2char_map[i++] = 'H';
	key2char_map[i++] = 'J';
	key2char_map[i++] = 'K';
	key2char_map[i++] = 'L';

	i = 44;
	key2char_map[i++] = 'Z';
	key2char_map[i++] = 'X';
	key2char_map[i++] = 'C';
	key2char_map[i++] = 'V';
	key2char_map[i++] = 'B';
	key2char_map[i++] = 'N';
	key2char_map[i++] = 'M';
}

FILE *FindAndConnectBarcodeReader(void)
{
	int fd;
	FILE *fp = NULL;
	char temp_bardcode_dev_file_name[20] = {0};

	InitKeymap();

	if (g_barcode_available) {
		fp = fopen(g_barcode_reader_dev_file_name, "rb");
		if (fp == NULL) {
			return NULL;
		}

		fd = fileno(fp);
		if (fd < 0) {
			return NULL;
		}

		strcpy(temp_bardcode_dev_file_name,g_barcode_reader_dev_file_name);
		if(ioctl(fd, EVIOCGNAME(sizeof(temp_bardcode_dev_file_name)), temp_bardcode_dev_file_name) < 0) {
			return NULL;
		}
	}

	return fp;
}

int ReadBarcode(FILE *fp, char *read_buf)
{
	int offset = 0;
	struct input_event ip;
	while (1) 
	{
		if (fread(&ip, sizeof(struct input_event), COUNT, fp));
		if ((ip.type == EV_KEY) && (ip.value == 1)) 
		{
#ifdef DEBUG_BARCODE
			DumpEvent(&ip);
#endif
			if (ip.code == KEY_LEFTSHIFT) 
			{
				continue;
			}

			//printf("ip.code = %d\n", ip.code);
			read_buf[offset] = key2char_map[ip.code];
			offset++;

			if (ip.code == KEY_ENTER) 
			{ /*|| BARCODE_LENGTH == offset*/
				read_buf[offset] = '\0';
				break;
			}
		}
	}

	return 0;
}

void *BarcodeReaderHandler(void *arg) 
{
	do 
	{
		if (barcode_handle == NULL) 
		{
			printf("Barcode Reader not found!!!\n");
			continue;
		} 
		else 
		{	// Read Barcode
			if (ReadBarcode(barcode_handle, g_test_results_to_db.PCBA_Number) != 0 ) 
			{
				printf("Error in reading barcode!\n");
			} 
			else 
			{
//				printf("BARCODE SCANNED!\n");
			}
		}
		
//		printf("PCBA Number scanned : %s\n", g_test_results_to_db.PCBA_Number);
		if (IsBarcodeValid(g_test_results_to_db.PCBA_Number)) 
		{
			g_barcode_read = BARCODE_SCANNED;
			GUIClosePCBAInputPopup();
		} 
		else 
		{
			printf("Invalid PCB barcode, please SCAN AGAIN!");
		}

		sleep(1);
	} while (1);
}
