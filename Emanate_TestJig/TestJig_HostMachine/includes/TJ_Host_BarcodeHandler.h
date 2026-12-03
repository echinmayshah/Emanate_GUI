#ifndef BARCODEHANDLER_H
#define BARCODEHANDLER_H

//#define DEBUG_BARCODE

#define BARCODE_NOT_SCANNED				0
#define BARCODE_SCANNED					1

#define FIND_BARCODE_READER_STR				"find"
#define CANCEL_BARCODE_READER_SEARCH_STR		"cancel"

int IsBarcodeValid(const char *code);
FILE *FindAndConnectBarcodeReader(void);
void *BarcodeReaderHandler(void *arg);

#endif /* BARCODEHANDLER_H */

