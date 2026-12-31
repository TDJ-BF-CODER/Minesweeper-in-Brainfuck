#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void emit_header(FILE *f){
    fprintf(f,"#include <stdio.h>\n#include <conio.h>\n#include <stdlib.h>\n");
    fprintf(f,"int main(int argc, char **argv){");
    fprintf(f,"unsigned char m[30000]={0};");
    fprintf(f,"unsigned char *p=m;");
    fprintf(f,"int show_count = 0;");
    fprintf(f,"if(argc > 1) show_count = atoi(argv[1]);");
}

void emit_debug(FILE *f){
    fprintf(f,"label: if(show_count > 0){ printf(\"\\n\"); printf(\"%%d(start with 0)\", p-m);");
    fprintf(f,"for(int i=0; i<show_count && i<30000; i++){");
    fprintf(f,"if(i%%20==0) printf(\"\\n\");");
    fprintf(f,"m[i] ? printf(\"%%3d \", m[i]) : printf(\"  . \");}printf(\"\\n\");}");
}

void emit_footer(FILE *f){
    fprintf(f,"return 0;}\n");
}

int getCFromFile(FILE *in)
{
    int c;
    while ((c = fgetc(in)) != EOF) {
        if (c=='+' || c=='-' || c=='>' || c=='<' || c=='[' || c==']' || c=='.' || c==',' || c=='/' || c=='#' || c=='\n') {
            return c;
        }
    }
    return EOF;
}

int main(int argc,char **argv){

    if(argc<2){
        printf("usage: %s program.txt [-o output]\n", argv[0]);
        return 1;
    }

    FILE *in=fopen(argv[1],"r");
    if(!in){
        perror("open");
        return 1;
    }

    int tempfile = 1;
    char tmpname[]="bf_tmp.c";
    FILE *out=fopen(tmpname,"w");

    emit_header(out);

    int c;
    int n;
    int depth=0;
    char outname[256];
    int use_option = 0;
    for(int i=2; i<argc; i++){
        if(strcmp(argv[i],"-o")==0){
            strcpy(outname,argv[i+1]);
            use_option = 1;
        }

        if(strcmp(argv[i],"-t")==0){
            tempfile = 0;
        }
    }

    while((c=getCFromFile(in))!=EOF){
        if(c=='/'){
            while((c=getCFromFile(in))!='\n' && c!=EOF);
            continue;
        }
        if(c=='#'){
            fprintf(out, "goto label;");
            continue;
        }
        if(c=='+'){
            n=1;
            while((c=getCFromFile(in))=='+') n++;
            fprintf(out,"*p+=%d;",n);
            if(c!=EOF) ungetc(c,in);
            continue;
        }
        if(c=='-'){
            n=1;
            while((c=getCFromFile(in))=='-') n++;
            fprintf(out,"*p-=%d;",n);
            if(c!=EOF) ungetc(c,in);
            continue;
        }
        if(c=='>'){
            n=1;
            while((c=getCFromFile(in))=='>') n++;
            fprintf(out,"p+=%d;",n);
            if(c!=EOF) ungetc(c,in);
            continue;
        }
        if(c=='<'){
            n=1;
            while((c=getCFromFile(in))=='<') n++;
            fprintf(out,"p-=%d;",n);
            if(c!=EOF) ungetc(c,in);
            continue;
        }
        if(c=='.'){
            fprintf(out,"putchar(*p);");
            continue;
        }
        if(c==','){
            fprintf(out,"*p=_getche();");
            continue;
        }
        if(c=='['){

            int a=getCFromFile(in);
            if(a=='-'){
                int b=getCFromFile(in);
                if(b==']'){
                    fprintf(out,"*p=0;");
                    continue;
                }
                ungetc(b,in);
            }

            if(a=='+'){
                int b=getCFromFile(in);
                if(b==']'){
                    fprintf(out,"*p=0;");
                    continue;
                }
                ungetc(b,in);
            }

            ungetc(a,in);

            fprintf(out,"while(*p){");
            depth++;
            continue;
        }

        if(c==']'){
            if(depth<=0){
                printf("syntax error\n");
                return 1;
            }
            fprintf(out,"}");
            depth--;
            continue;
        }    
    }

    if(depth!=0){
        printf("syntax error: unmatched [\n");
        return 1;
    }
    
    emit_debug(out);
    emit_footer(out);

    fclose(in);
    fclose(out);
    if(!use_option){
        strcpy(outname, "a");
    }

    char cmd[512];

    sprintf(cmd,"gcc -O3 %s -o %s",tmpname,outname);
    system(cmd);

    if(tempfile) remove(tmpname);

    return 0;
}
