#include <stdio.h>
#include <string.h>
#include "decode.h"
#include "common.h"
#include "types.h"
#include "encode.h"

//read and validate the decode arguments
Status read_and_validate_decode_args(char *argv[], DecodeInfo *decInfo)
{
    //Validate stego image extension
    if (strstr(argv[2], ".bmp") == NULL)
    {
        printf("ERROR: Stego image should be a .bmp file\n");
        return e_failure;
    }
    decInfo->stego_image_fname = argv[2];

    //Validate output filename (optional)
    if (argv[3] != NULL)
    {
        if (strchr(argv[3], '.') != NULL)
        {
            printf("ERROR: Don't provide extension for output file\n");
            return e_failure;
        }
        strcpy(decInfo->output_fname, argv[3]);
    }
    else
    {
        strcpy(decInfo->output_fname, "output");
    }
    //return success
    return e_success;
}
// do decoding
Status do_decoding(DecodeInfo *decInfo)
{
    printf("INFO: Selected Decoding\n");
    printf("INFO: Stego Image File : %s\n", decInfo->stego_image_fname);
    printf("INFO: Output File : %s\n", decInfo->output_fname);
    // Open the required files for decoding
    printf("INFO: Opening required files\n");
    if (open_decode_files(decInfo) == e_failure)
        return e_failure;
    printf("Done\n");
    // Skip the 54-byte BMP header
    skip_bmp_header(decInfo->fptr_stego_image);
    // Store the decoded magic string
    char magic[10];
    // Decode the magic string from the image
    printf("INFO: Decoding magic string\n");
    decode_magic_string(magic, decInfo);
    // Store the user-entered magic string
    char user_magic[10];
    // Ask the user to enter the magic string
    printf("Enter Magic String : ");
    // Read the magic string from the user
    scanf("%s", user_magic);
    // Display the decoded magic string
    printf("INFO: Magic String Matched\n");
    printf("INFO: Decoding secret file extension...");
    printf("Decoded Magic String = %s\n", magic);

    // Compare decoded and user-entered magic strings
    if (strcmp(magic, user_magic) != 0)
    {
        // Display mismatch message
        printf("Magic String Mismatch\n");

        // Return failure if magic strings do not match
        return e_failure;
    }
    else
    {
        printf("Entered and Decoded Magic String Both Matched\n");
    }
    // Decode the size of the secret file extension
    decode_secret_file_extn_size(decInfo);
    // Display the extension size
    printf("Extension Size = %d\n", decInfo->extn_size);
    // Decode the secret file extension
    decode_secret_file_extn(decInfo);
    // Display the decoded extension
    printf("Extension = %s\n", decInfo->extn_output_file);
    printf("Done\n");
    // Open the output file and return failure if it cannot be created
    printf("INFO: Opening output file\n");
    if (open_output_file(decInfo) == e_failure)
    {
        return e_failure;
    }
    printf("Done\n");
    // Decode the size of the secret file
    printf("INFO: Decoding secret file size\n");
    decode_secret_file_size(decInfo);
    // Display the secret file size
    printf("Secret File Size = %d\n", decInfo->size_output_file);
    // Decode the secret file data
    printf("INFO: Decoding secret file data\n");
    decode_secret_file_data(decInfo);
    // Display the secret file data
    printf("Secret file data = %s\n", decInfo->extn_output_file);
    // Close the stego image file
    fclose(decInfo->fptr_stego_image);
    // Close the output file
    fclose(decInfo->fptr_output);
    // Return success after successful decoding
    return e_success;
}
// Open Files
Status open_decode_files(DecodeInfo *decInfo)
{
    // Open the stego image file in binary read mode
    decInfo->fptr_stego_image = fopen(decInfo->stego_image_fname, "rb");
    // Check if the file opened successfully
    if (decInfo->fptr_stego_image == NULL)
    {
        // Display the file opening error
        perror("fopen");
        // Return failure if file cannot be opened
        return e_failure;
    }
    // Return success after opening the file
    return e_success;
}
// open output file
Status open_output_file(DecodeInfo *decInfo)
{
    // Append the decoded file extension to the output filename
    strcat(decInfo->output_fname, decInfo->extn_output_file);

    // Create the output file in binary write mode
    decInfo->fptr_output = fopen(decInfo->output_fname, "wb");

    // Check whether the output file was created successfully
    if (decInfo->fptr_output == NULL)
    {
        perror("fopen");
        return e_failure;
    }

    return e_success;
}
// Skip BMP Header
Status skip_bmp_header(FILE *fptr_stego_image)
{
    // Move the file pointer to the end of the BMP header
    fseek(fptr_stego_image, 54, SEEK_SET);
    // Return success after skipping the header
    return e_success;
}
// Decode the Magic String
Status decode_magic_string(char *magic_string, DecodeInfo *decInfo)
{
    // Buffer to store 8 bytes read from the image
    char image_buffer[8];
    // Read and decode each character of the magic string
    for (int i = 0; i < strlen(MAGIC_STRING); i++)
    {
        // Read 8 bytes from the stego image
        fread(image_buffer, 8, 1, decInfo->fptr_stego_image);
        // Decode one character from the LSBs
        decode_lsb_to_byte(&magic_string[i], image_buffer);
    }
    // Add the null terminator to the decoded string
    magic_string[strlen(MAGIC_STRING)] = '\0';
    // Return success after decoding the magic string
    return e_success;
}
// decode the secret file extension size
Status decode_secret_file_extn_size(DecodeInfo *decInfo)
{
    // Buffer to store 32 bytes read from the image
    char image_buffer[32];
    // Read 32 bytes from the stego image
    fread(image_buffer, 32, 1, decInfo->fptr_stego_image);
    // Decode the extension size from the LSBs
    decode_lsb_to_int((int *)&decInfo->extn_size, image_buffer);
    // Return success after decoding the extension size
    return e_success;
}
// decode the secret file extension
Status decode_secret_file_extn(DecodeInfo *decInfo)
{
    // Buffer to store 8 bytes read from the image
    char image_buffer[8];
    // Read and decode each character of the file extension
    for (int i = 0; i < decInfo->extn_size; i++)
    {
        // Read 8 bytes from the stego image
        fread(image_buffer, 8, 1, decInfo->fptr_stego_image);
        // Decode one extension character from the LSBs
        decode_lsb_to_byte(&decInfo->extn_output_file[i], image_buffer);
    }
    // Add the null terminator to the extension string
    decInfo->extn_output_file[decInfo->extn_size] = '\0';
    // Return success after decoding the extension
    return e_success;
}
// decode the secret file size
Status decode_secret_file_size(DecodeInfo *decInfo)
{
    // Buffer to store 32 bytes read from the image
    char image_buffer[32];
    // Read 32 bytes from the stego image
    fread(image_buffer, 32, 1, decInfo->fptr_stego_image);
    // Decode the secret file size from the LSBs
    decode_lsb_to_int((int *)&decInfo->size_output_file, image_buffer);
    // Return success after decoding the file size
    return e_success;
}
// decode the secret file data
Status decode_secret_file_data(DecodeInfo *decInfo)
{
    // Buffer to store 8 bytes read from the image
    char image_buffer[8];
    // Variable to store one decoded character
    char ch;
    // Read and decode each byte of the secret file
    for (int i = 0; i < decInfo->size_output_file; i++)
    {
        // Read 8 bytes from the stego image
        fread(image_buffer, 8, 1, decInfo->fptr_stego_image);
        // Decode one character from the LSBs
        decode_lsb_to_byte(&ch, image_buffer);
        // Write the decoded character to the output file
        fwrite(&ch, 1, 1, decInfo->fptr_output);
    }
    // Return success after decoding the secret file
    return e_success;
}
// Decode the lsb to byte
Status decode_lsb_to_byte(char *data, char *image_buffer)
{
    // Initialize the decoded byte to zero
    *data = 0;
    // Decode one byte from the LSBs of 8 image bytes
    for (int i = 0; i < 8; i++)
    {
        // Extract the LSB and build the decoded byte
        *data = (*data << 1) | (image_buffer[i] & 1);
    }
    // Return success after decoding one byte
    return e_success;
}
// decode lsb to int
Status decode_lsb_to_int(int *size, char *image_buffer)
{
    // Initialize the decoded integer to zero
    *size = 0;
    // Decode one integer from the LSBs of 32 image bytes
    for (int i = 0; i < 32; i++)
    {
        // Extract the LSB and build the decoded integer
        *size = (*size << 1) | (image_buffer[i] & 1);
    }
    // Return success after decoding the integer
    return e_success;
}