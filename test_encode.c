#include <stdio.h>
#include <string.h>
#include "encode.h"
#include "decode.h"
#include "types.h"
// check operation type
OperationType check_operation_type(char *argv[]);
int main(int argc, char *argv[])
{
    // check command line arguments
    if (argc < 2)
    {
        printf("Error:Invalid arguments\n");
        return 0;
    }
    OperationType ret;
    // call check_operation_type()
    ret = check_operation_type(argv);
    // check encode operation
    if (ret == e_encode)
    {
        // create EncodeInfo structure
        EncodeInfo encinfo;
        // print encode operation
        printf("Encode Operation\n");
        // read and validate arguments
        if (read_and_validate_encode_args(argv, &encinfo) == e_success)
        {
            // copy secret file extension
            strcpy(encinfo.extn_secret_file, strchr(encinfo.secret_fname, '.'));
            // call do_encoding()
            if (do_encoding(&encinfo) == e_success)
            {
                // print encoding successful
                printf("Encoding completed successfully\n");
            }
            else
            {
                // print encoding failed
                printf("Encoding Failed\n");
            }
        }
        else
        {
            // print argument validation failed
            printf("Argument Validation Failed\n");
        }
    }
    else if (ret == e_decode)
    {
        // Create DecodeInfo structure
        DecodeInfo decInfo;
        // Print decode operation
        printf("Decode Operation\n");

        // Read and validate arguments
        if (read_and_validate_decode_args(argv, &decInfo) == e_success)
        {
            // Call do_decoding()
            if (do_decoding(&decInfo) == e_success)
            {
                // Print decoding successful
                printf("Decoding completed Successful\n");
            }
            else
            {
                // Print decoding failed
                printf("Decoding Failed\n");
            }
        }
    }
    else
    {
        // print unsupported operation
        printf("Unsupported Operation\n");
    }
    return 0;
}
// check operation type
OperationType check_operation_type(char *argv[])
{
    // check the argv[1] is -e or not
    if (strcmp(argv[1], "-e") == 0)
    {
        return e_encode;
    }
    // check the argv[1] is -d  or not
    else if (strcmp(argv[1], "-d") == 0)
    {
        return e_decode;
    }
    // otherwise e_unsupported
    else
    {
        return e_unsupported;
    }
}
