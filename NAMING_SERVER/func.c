#include <stdio.h>
#include <stdlib.h>
#include <strings.h>
void writetofile(char* files,char* buffer){
    FILE* file;
    file = fopen(files,"w");
    if(file == NULL){
        printf("Unable to open file\n");
        return;
    }
    fprintf(file,"%s",buffer);
    fclose(file);
    printf("Data has been written to the file.\n");
    return;
}
int main()
{
    char files[100] = {'\0'},buffer[1024] = {'\0'};
    scanf("%s",files);
    files[strlen(files)] = '\0';
    scanf("%s",buffer);
    buffer[strlen(buffer)] = '\0';
    writetofile(files,buffer);
    return 0;
}