#include<stdio.h>
#include<string.h>
#include<math.h>
void calcHistory(void);
void calcHelp(void);
void calc(char *com_name){
int runCalc = 1;
float a,b;
float result;
char calc_com[20];
     while(runCalc == 1){
            printf("%s > ",com_name);
            scanf(" %19s",calc_com);
            FILE *his_calc;
            his_calc = fopen("calc_his.txt","a");
            if(his_calc == NULL){
            	printf("Warning (calc_his.txt): Permission denied\n");
            }else{
            fprintf(his_calc,"%s\n",calc_com);
            fclose(his_calc);
            }
            if(strcmp(calc_com,"add") == 0 || strcmp(calc_com,"ADD") == 0){
               printf("a > ");
               scanf(" %f",&a);
               printf("b > ");
               scanf(" %f",&b);
               result = a+b;
               printf("result: %.2f\n",result);
            }else if(strcmp(calc_com,"sub") == 0 || strcmp(calc_com,"SUB") == 0){
               printf("a > ");
               scanf(" %f",&a);
               printf("b > ");
               scanf(" %f",&b);
               result = a-b;
               printf("result: %.2f\n",result);
            }else if(strcmp(calc_com,"mul") == 0 || strcmp(calc_com,"MUL") == 0){
               printf("a > ");
               scanf(" %f",&a);
               printf("b > ");
               scanf(" %f",&b);
               result = a*b;
               printf("result: %.2f\n",result);
            }else if(strcmp(calc_com,"div") == 0 || strcmp(calc_com,"DIV") == 0){
               printf("a > ");
               scanf(" %f",&a);
               printf("b > ");
               scanf(" %f",&b);
               if(b == 0){
                printf("bash:// 0 isn't divisible\n");
               }else{
               result = a/b;
               printf("result: %.2f\n",result);
               }
            }else if(strcmp(calc_com,"square") == 0 || strcmp(calc_com,"SQUARE") == 0){
               printf("a > ");
               scanf(" %f",&a);
               result = a*a;
               printf("result: %.2f\n",result);
            }else if(strcmp(calc_com,"cube") == 0 || strcmp(calc_com,"CUBE") == 0){
               printf("a > ");
               scanf(" %f",&a);
               result = a*a*a;
               printf("result: %.2f\n",result);
            }else if(strcmp(calc_com,"sqrt") == 0 || strcmp(calc_com,"SQRT") == 0){
            printf("a > ");
            scanf(" %f",&a);
            if(a >= 0){
            result = sqrt(a);
            printf("result: %.2f\n",result);
            }else{
                printf("bash:// a is negative\n");
            }
            }else if(strcmp(calc_com,"cbrt") == 0 || strcmp(calc_com,"CBRT") == 0){
            printf("a > ");
            scanf(" %f",&a);
            result = cbrt(a);
            printf("result: %.2f\n",result);
            }else if (strcmp(calc_com, "exit_calc") == 0 || strcmp(calc_com, "EXIT_CALC") == 0) {
                runCalc = 0;
                printf("out calc\n");
            }else if(strcmp(calc_com,"calc_clear") == 0 || strcmp(calc_com,"CALC_CLEAR") == 0){
                printf("\033[H\033[2J");
                fflush(stdout);
            }else if(strcmp(calc_com,"calc_history") == 0 || strcmp(calc_com,"CALC_HISTORY") == 0){
            	calcHistory();
            }else if(strcmp(calc_com,"calc_help") == 0 || strcmp(calc_com,"CALC_HELP") == 0){
            	calcHelp();
            }else{
                printf("bash:// %s not found\n",calc_com);
            }
     }
}
void help(void){
    printf("helps:\n");
    printf("calculator: calc\n");
    printf("help: help\n");
    printf("clear: shell_clear\n");
    printf("exit: exit_shell\n");
    printf("version: --ver\n");
    printf("history: shell_history\n");
}
void calcHistory(void){
     char calc_com[200];
     FILE *calc = fopen("calc_his.txt","r");
     if(calc == NULL){
         printf("history is null\n");
     }else{
         while(fscanf(calc,"%199s",calc_com) == 1){
             printf("%s\n",calc_com);
         }
         fclose(calc);
     }
}
void calcHelp(void){
	printf("for addition: add\n");
	printf("for substraction: sub\n");
	printf("for product: mul\n");
	printf("for divide: div\n");
	printf("for square root: sqrt\n");
	printf("for cube root: cbrt\n");
	printf("for cube: cube\n");
	printf("for square: square\n");
	printf("for history: calc_history\n");
	printf("for clear: calc_clear\n");
	printf("for exit: exit_calc\n");
	printf("for help: calc_help\n");
}
void history(void){
    char his_com[200];
    FILE *fp = fopen("history.txt","r");
    if(fp == NULL){
        printf("history is null\n");
    }else{
        while(fscanf(fp,"%199s",his_com) == 1){
            printf("%s\n",his_com);
        }
        fclose(fp);
    }
}

int shell_main(void){
    printf("Welcome to aTDFPu-38S1\n\n");
    printf("all Type Data Filter and Processing unit-38S1\n\n");
    int run = 1;
    char command[300];
    char com_name[100] = "aTDFPu-38S1";
    while(run == 1){
        printf("\033[32m%s > \033[0m", com_name);
        fflush(stdout);
        scanf(" %299s",command);
            FILE *his_file;
            his_file = fopen("history.txt","a");  
            if(his_file == NULL){
            	printf("Warning (history.txt): Permission denied\n");
            }else{            
            fprintf(his_file,"%s\n",command);
            fclose(his_file);
            }
        if(strcmp(command,"exit_shell") == 0 || strcmp(command,"EXIT_SHELL") == 0){
            run = 0;
        }else if(strcmp(command,"calc") == 0 || strcmp(command,"CALC") == 0){
            printf("In calc\n");
            calc(com_name);
        }else if(strcmp(command,"--ver") == 0 || strcmp(command,"--VER") == 0){
            printf("v1.0.0\n");
        }else if(strcmp(command,"shell_clear") == 0 || strcmp(command,"SHELL_CLEAR") == 0){
            printf("\033[H\033[2J");
                fflush(stdout);
        }else if(strcmp(command,"shell_help") == 0 || strcmp(command,"SHELL_HELP") == 0){
            help();
        }else if(strcmp(command,"shell_history") == 0 || strcmp(command,"SHELL_HISTORY") == 0){
            history();
        }else{
            printf(" bash:// %s not found\n",command);
        }
    }
    return 0;
}
