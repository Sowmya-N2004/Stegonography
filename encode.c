#include <stdio.h>
#include <string.h>
#include "encode.h"
#include "types.h"

//read and validate arguments
Status read_and_validate_encode_args(char *argv[], EncodeInfo *encInfo)
{
    // Validate source image extension 
    if (strstr(argv[2], ".bmp") == NULL)
    {
        printf("ERROR: Source image should be a .bmp file\n");
        return e_failure;
    }
    encInfo->src_image_fname = argv[2];
    // Validate secret file extension 
    if (strchr(argv[3], '.') == NULL)
    {
        printf("ERROR: Secret file should have a valid extension\n");
        return e_failure;
    }
    encInfo->secret_fname = argv[3];

    // Validate output image (optional) 
    if (argv[4] != NULL)
    {
        if (strstr(argv[4], ".bmp") == NULL)
        {
            printf("ERROR: Output image should be a .bmp file\n");
            return e_failure;
        }
        encInfo->stego_image_fname = argv[4];
    }
    else
    {
        encInfo->stego_image_fname = "stego.bmp";
    }
    //return success
    return e_success;
}
// do encoding
Status do_encoding(EncodeInfo *encinfo)
{
    printf("INFO: Selected Encoding\n");
    printf("INFO: Source Image File : %s\n", encinfo->src_image_fname);
    printf("INFO: Secret File : %s\n", encinfo->secret_fname);
    printf("INFO: Output Image : %s\n\n", encinfo->stego_image_fname);
    // open required files
    printf("INFO: Opening required files\n");
    if (open_files(encinfo) == e_failure)
    {
        printf("Error Unable to open files\n");
        return e_failure;
    }
    printf("Done\n");
    // check the source image has enough capacity or not
    printf("INFO: Checking image capacity\n");
    if (check_capacity(encinfo) == e_failure)
    {
        printf("Error: Insufficient image capacity\n");
        return e_failure;
    }
    printf("Done\n");
    // copy the bmp header to the output image
    printf("INFO: Copying BMP header\n");
    if (copy_bmp_header(encinfo->fptr_src_image, encinfo->fptr_stego_image) == e_failure)
    {
        printf("Error can't copy the bmp header\n");
        return e_failure;
    }
    printf("Done\n");
    // encode the magic string into the image
    printf("INFO: Encoding magic string\n");
    if (encode_magic_string(MAGIC_STRING, encinfo) == e_failure)
    {
        printf("Error encoding magic string\n");
        return e_failure;
    }
    printf("Done\n");
    // encode the secret file extension size
    printf("INFO: Encoding secret file extension size\n");
    if (encode_secret_file_extn_size(strlen(encinfo->extn_secret_file), encinfo) == e_failure)
    {
        printf("Error encoding extension size\n");
        return e_failure;
    }
    printf("Done\n");
    // encode the secret file extension
    printf("INFO: Encoding secret file extension\n");
    if (encode_secret_file_extn(encinfo->extn_secret_file, encinfo) == e_failure)
    {
        printf("Error encoding extension\n");
        return e_failure;
    }
    printf("Done\n");
    // encode the secret file size
    printf("INFO: Encoding secret file size\n");
    if (encode_secret_file_size(encinfo->size_secret_file, encinfo) == e_failure)
    {
        printf("Error encoding secret file size\n");
        return e_failure;
    }
    printf("Done\n");
    // encode secret file data
    printf("INFO: Encoding secret file data\n");
    if (encode_secret_file_data(encinfo) == e_failure)
    {
        printf("Error encoding secret file data\n");
        return e_failure;
    }
    printf("Done\n");
    // copy the remaining image data
    printf("INFO: Copying remaining image data\n");
    if (copy_remaining_img_data(encinfo->fptr_src_image, encinfo->fptr_stego_image) == e_failure)
    {
        printf("Error copying remaining image data\n");
        return e_failure;
    }
    printf("Done\n");
    //return success
    return e_success;
}
// open the files   
Status open_files(EncodeInfo *encInfo)
{
    // open the source image in read mode
    encInfo->fptr_src_image = fopen(encInfo->src_image_fname, "rb");
    // check the source image file opened or not
    if (encInfo->fptr_src_image == NULL)
    {
        printf("Unable to open source image file\n");
        return e_failure;
    }
    // open the secret file in read mode
    encInfo->fptr_secret = fopen(encInfo->secret_fname, "rb");
    // check the secret file is opened or not
    if (encInfo->fptr_secret == NULL)
    {
        printf("Unable to open secret file\n");
        return e_failure;
    }
    // create the stego image file in write
    encInfo->fptr_stego_image = fopen(encInfo->stego_image_fname, "wb");
    // check the stegi image file is created or not
    if (encInfo->fptr_stego_image == NULL)
    {
        printf("Unable to create stego image file\n");
        return e_failure;
    }
    // return success
    return e_success;
}
// check capacity
Status check_capacity(EncodeInfo *encInfo)
{
    // get image capacity
    encInfo->image_capacity = get_image_size_for_bmp(encInfo->fptr_src_image);
    // get secret file size
    encInfo->size_secret_file = get_file_size(encInfo->fptr_secret);
    // check image capacity is enough or not
    if (encInfo->image_capacity > ((2 + 4 + 4 + 4 + encInfo->size_secret_file) * 8))
    {
        // return e_success
        return e_success;
    }
    else
    {
        // otherwise return failure
        return e_failure;
    }
}
// get image size for bmp
uint get_image_size_for_bmp(FILE *fptr_image)
{
    uint width, height;
    // Seek to 18th byte
    fseek(fptr_image, 18, SEEK_SET);
    // Read the width (an int)
    fread(&width, sizeof(int), 1, fptr_image);
    printf("width=%u\n", width);
    // Read the height (an int)
    fread(&height, sizeof(int), 1, fptr_image);
    printf("height=%u\n", height);
    // Move file pointer to the beginning of file
    rewind(fptr_image);
    // Return image capacity
    return width * height * 3;
}
// get file size
uint get_file_size(FILE *fptr)
{
    // move file pointer to end of file
    fseek(fptr, 0, SEEK_END);
    // get file size
    uint size = ftell(fptr);
    // move file pointer back to beginning
    rewind(fptr);
    // return file size
    return size;
}
// copy bmp header
Status copy_bmp_header(FILE *fptr_src_image, FILE *fptr_dest_image)
{
    char header[54];
    // read 54 bytes for src
    if (fread(header, 54, 1, fptr_src_image) != 1)
        return e_failure;
    // write 54 bytes for destination
    if (fwrite(header, 54, 1, fptr_dest_image) != 1)
        return e_failure;
    // return success
    return e_success;
}
// encode magic string
Status encode_magic_string(const char *magic_string, EncodeInfo *encInfo)
{
    char image_buffer[8];
    // loop for magic string len times
    for (int i = 0; magic_string[i] != '\0'; i++)
    {
        // read the 8bytes of data from beautiful.bmp and store into image buffer
        fread(image_buffer, 8, 1, encInfo->fptr_src_image);
        // encode one character into image buffer
        encode_byte_to_lsb(magic_string[i], image_buffer);
        // write the image_buffer 8bytes of data into stego.bmp
        fwrite(image_buffer, 8, 1, encInfo->fptr_stego_image);
    }
    // return e_success
    return e_success;
}
// encode secret file extension size
Status encode_secret_file_extn_size(int size, EncodeInfo *encInfo)
{
    char image_buffer[32];
    // get the extension from the secret file
    char *ext = strstr(encInfo->secret_fname, ".");
    strcpy(encInfo->extn_secret_file, ext);
    // get the length of the extension
    int len = strlen(encInfo->extn_secret_file);
    // read 32 bytes from the beautiful.bmp and store into the image buffer
    fread(image_buffer, 32, 1, encInfo->fptr_src_image);
    // encode int to lsb that is(len of extension,image buffer)
    encode_int_to_lsb(size, image_buffer);
    // write the 32 bytes of encoded data into the stego.bmp
    fwrite(image_buffer, 32, 1, encInfo->fptr_stego_image);
    // return success
    return e_success;
}
// encode secret file extension
Status encode_secret_file_extn(const char *file_extn, EncodeInfo *encInfo)
{
    char image_buffer[8];
    // run the loop for 8 times
    for (int i = 0; file_extn[i] != '\0'; i++)
    {
        // read 8 bytes from the beautiful.bmp image
        fread(image_buffer, 8, 1, encInfo->fptr_src_image);
        // encode the bytes to lsb form file extension and image
        encode_byte_to_lsb(file_extn[i], image_buffer);
        // write 8 bytes into the stego.bmp image
        fwrite(image_buffer, 8, 1, encInfo->fptr_stego_image);
    }
    // return success
    return e_success;
}
// encode the secret file size
Status encode_secret_file_size(long file_size, EncodeInfo *encInfo)
{
    char image_buffer[32];
    // read the 32 bytes from source image
    fread(image_buffer, 32, 1, encInfo->fptr_src_image);
    // encode int to lsb from file size and image buffer
    encode_int_to_lsb((int)file_size, image_buffer);
    // write the 32 bytes into the stego.bmp image
    fwrite(image_buffer, 32, 1, encInfo->fptr_stego_image);
    // return success
    return e_success;
}
// encode the secret file data
Status encode_secret_file_data(EncodeInfo *encInfo)
{
    // Create an 8-byte image buffer
    char image_buffer[8];
    // Store one character from the secret file
    char ch;
    // Move secret file pointer to the beginning
    rewind(encInfo->fptr_secret);
    // Read one character until EOF
    while (fread(&ch, 1, 1, encInfo->fptr_secret) > 0)
    {
        // Read 8 bytes from source image
        fread(image_buffer, 8, 1, encInfo->fptr_src_image);
        // Encode one character into 8 image bytes
        encode_byte_to_lsb(ch, image_buffer);
        // Write encoded bytes to stego image
        fwrite(image_buffer, 8, 1, encInfo->fptr_stego_image);
    }
    // Return success
    return e_success;
}
// encoding byte to lsb
Status encode_byte_to_lsb(char data, char *image_buffer)
{
    // loop for 8 times
    for (int i = 0; i < 8; i++)
    {
        // clear the lsb of image buffer
        image_buffer[i] = image_buffer[i] & (~1);
        // get 1 bit from msb of data
        int bit = (data >> (7 - i));
        // shift the get 1 bit to lsb side
        bit = bit & 1;
        // set the get bit and image buffer and store into image buffer
        image_buffer[i] = image_buffer[i] | bit;
    }
    return e_success;
}
// encode int to lsb
Status encode_int_to_lsb(int size, char *image_buffer)
{
    // run the loop for 32 times
    for (int i = 0; i < 32; i++)
    {
        // clear the lsb of image buffer
        image_buffer[i] = image_buffer[i] & (~1);
        // get 1 bit from msb of size
        int bit = (size >> (31 - i));
        // shift the get 1 bit to lsb side
        bit = bit & 1;
        // set the get bit and image buffer and store into image buffer
        image_buffer[i] = image_buffer[i] | bit;
    }
    return e_success;
}
// copy remaining image data
Status copy_remaining_img_data(FILE *fptr_src, FILE *fptr_dest)
{
    // Declare a character variable
    char ch;
    // Read one character until end of source file
    while (fread(&ch, 1, 1, fptr_src) > 0)
    {
        // Write one character to destination file
        fwrite(&ch, 1, 1, fptr_dest);
    }
    // Return success
    return e_success;
}