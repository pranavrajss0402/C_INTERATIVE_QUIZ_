#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <time.h>

#define MAXQ 100
#define MAXL 300
#define MAX_USER 30
#define TOTAL_SETS 4

/* ---------- USER CONFIG ---------- */
const char *files[TOTAL_SETS] = {"cp.txt", "text.txt", "set3.txt", "set4.txt"};
#define TIMER_LIMIT 60
#define RED "\033[1;31m"
#define GREEN "\033[1;32m"
#define RESET "\033[0m"

/* ---------- STRUCTS ---------- */
typedef struct {
    char q[200], a[100], b[100], c[100], d[100];
    char ans;
} Quiz;

typedef struct {
    char username[20];
    int completed[TOTAL_SETS];
    int highscore[TOTAL_SETS];
    char lastDate[20];
    int lastSet;    /* -1 if none */
    int lastIndex;  /* index of next question */
    int lastScore;  /* score so far */
} Progress;

Progress P;

/* ---------- UTILITIES ---------- */
int isValidUsername(const char *u) {
    for (int i = 0; u[i]; i++)
        if (!isalnum((unsigned char)u[i])) return 0;
    return 1;
}

int loadQuestions(const char *filename, Quiz qlist[]) {
    FILE *fp = fopen(filename, "r");
    if (!fp) {
        printf("File error: %s\n", filename);
        return 0;
    }

    char line[MAXL];
    int count = 0;
    while (fgets(line, sizeof(line), fp) && count < MAXQ) {
        line[strcspn(line, "\r\n")] = 0;
        if (strlen(line) == 0) continue;

        char *token = strtok(line, "|");
        if (!token) continue; strncpy(qlist[count].q, token, sizeof(qlist[count].q)-1);
        token = strtok(NULL, "|"); if (!token) continue; strncpy(qlist[count].a, token, sizeof(qlist[count].a)-1);
        token = strtok(NULL, "|"); if (!token) continue; strncpy(qlist[count].b, token, sizeof(qlist[count].b)-1);
        token = strtok(NULL, "|"); if (!token) continue; strncpy(qlist[count].c, token, sizeof(qlist[count].c)-1);
        token = strtok(NULL, "|"); if (!token) continue; strncpy(qlist[count].d, token, sizeof(qlist[count].d)-1);
        token = strtok(NULL, "|"); if (!token) continue;
        qlist[count].ans = toupper((unsigned char)token[0]);

        qlist[count].a[sizeof(qlist[count].a)-1] = '\0';
        qlist[count].b[sizeof(qlist[count].b)-1] = '\0';
        qlist[count].c[sizeof(qlist[count].c)-1] = '\0';
        qlist[count].d[sizeof(qlist[count].d)-1] = '\0';
        count++;
    }
    fclose(fp);
    return count;
}

void shuffleQuestions(Quiz qlist[], int total) {
    for (int i = total - 1; i > 0; i--) {
        int j = rand() % (i + 1);
        Quiz tmp = qlist[i]; qlist[i] = qlist[j]; qlist[j] = tmp;
    }
}

/* ---------- PROGRESS IO ---------- */
void loadProgress() {
    FILE *fp = fopen("progress.txt", "r");
    if (!fp) {
        memset(&P, 0, sizeof(P));
        P.lastSet = -1; P.lastIndex = 0; P.lastScore = 0; return;
    }
    int scanned = fscanf(fp, "%19s %d %d %d %d %d %d %d %d %19s %d %d %d",
           P.username,
           &P.completed[0], &P.completed[1], &P.completed[2], &P.completed[3],
           &P.highscore[0], &P.highscore[1], &P.highscore[2], &P.highscore[3],
           P.lastDate,
           &P.lastSet, &P.lastIndex, &P.lastScore);
    if (scanned < 13) {
        if (P.username[0]=='\0') strcpy(P.username,"guest");
        for (int i=0;i<TOTAL_SETS;i++){ if(scanned<2+i) P.completed[i]=0; if(scanned<6+i) P.highscore[i]=0; }
        if(scanned<10) P.lastDate[0]='\0';
        P.lastSet=-1; P.lastIndex=0; P.lastScore=0;
    }
    fclose(fp);
}

void saveProgress() {
    FILE *fp = fopen("progress.txt", "w");
    if (!fp) return;
    fprintf(fp, "%s %d %d %d %d %d %d %d %d %s %d %d %d\n",
            P.username,
            P.completed[0], P.completed[1], P.completed[2], P.completed[3],
            P.highscore[0], P.highscore[1], P.highscore[2], P.highscore[3],
            P.lastDate,
            P.lastSet, P.lastIndex, P.lastScore);
    fclose(fp);
}

/* ---------- QUIZ FLOW ---------- */
void startQuiz(int set) {
    Quiz qlist[MAXQ];
    int total = loadQuestions(files[set], qlist);
    if (total==0){ printf("No questions in set %d\n", set+1); return; }
    shuffleQuestions(qlist,total);

    int timer = TIMER_LIMIT;
    printf("\n=== Starting Set %d ===\nTime Limit: %d seconds\nType Q to quit anytime\nPress Enter to start...", set+1,timer);
    while(getchar()!='\n'); /* consume leftover newline */
    time_t start = time(NULL);

    int startIndex = 0, score = 0;
    if(P.lastSet==set && P.lastIndex>0){
        startIndex=P.lastIndex; score=P.lastScore;
        printf("\nResuming from question %d (score so far: %d)\n", startIndex+1,score);
    }

    char givenAns[MAXQ]; char correctAns[MAXQ];
    for(int i=0;i<total;i++){ givenAns[i]='-'; correctAns[i]=qlist[i].ans; }

    for(int i=startIndex;i<total;i++){
        if(difftime(time(NULL), start)>=timer){ printf("\n\n? Time Over!\n"); break; }

        printf("\nQ%d: %s\nA. %s\nB. %s\nC. %s\nD. %s\nYour answer (A/B/C/D or Q to quit): ",
               i+1, qlist[i].q, qlist[i].a, qlist[i].b, qlist[i].c, qlist[i].d);

        char input[16]; if(!fgets(input,sizeof(input),stdin)){ P.lastSet=set; P.lastIndex=i; P.lastScore=score; saveProgress(); printf("\nInput error — progress saved.\n"); return; }
        char ch='\0'; for(int k=0;input[k];k++){ if(!isspace((unsigned char)input[k])){ch=input[k]; break;} }
        if(ch=='\0'){ i--; continue; }
        ch = toupper((unsigned char)ch);
        if(ch=='Q'){ P.lastSet=set; P.lastIndex=i; P.lastScore=score; saveProgress(); printf("\nQuiz stopped. Progress saved.\n"); return; }
        if(ch!='A' && ch!='B' && ch!='C' && ch!='D'){ printf("Invalid input. A/B/C/D or Q.\n"); i--; continue; }

        givenAns[i]=ch; correctAns[i]=qlist[i].ans;

        /* ? Correct answer display Option C */
        if(ch==qlist[i].ans){
            printf(GREEN "Correct!\nCorrect Answer: %c (Your answer: %c)\n" RESET, qlist[i].ans,ch);
            score++;
        } else {
            printf(RED "Wrong!\nCorrect Answer: %c (Your answer: %c)\n" RESET, qlist[i].ans,ch);
        }

        if(score>P.highscore[set]) P.highscore[set]=score;
        P.lastSet=set; P.lastIndex=i+1; P.lastScore=score; saveProgress();
    }

    if(P.lastIndex>=total){ P.completed[set]=1; P.lastSet=-1; P.lastIndex=0; P.lastScore=0; saveProgress(); }

    printf("\n====================\nYour Score: %d/%d\n", score,total);
    printf("\n=== Correct Answers (attempted) ===\n");
    for(int i=0;i<total;i++){ char your=givenAns[i]; if(your=='-')your=' '; printf("Q%d : Correct = %c | Your = %c\n", i+1, correctAns[i], your); }
}

/* ---------- DASHBOARD & LOGIN ---------- */
void dashboard(){
    int choice;
    if(P.lastSet!=-1 && P.lastSet>=0 && P.lastSet<TOTAL_SETS){
        printf("\n?? Unfinished quiz Set %d (next q: %d)\n1. Resume\n2. Skip\nChoose: ", P.lastSet+1,P.lastIndex+1);
        int c=0; if(scanf("%d",&c)==1){ getchar(); if(c==1){ startQuiz(P.lastSet); } } else getchar();
    }

    while(1){
        printf("\n========= DASHBOARD =========\nUser: %s\nDate: %s\n------------------------------\n", P.username,P.lastDate);
        for(int i=0;i<TOTAL_SETS;i++) printf("Set %d - Completed: %d | Highscore: %d\n", i+1,P.completed[i],P.highscore[i]);
        printf("------------------------------\n1. Start Set 1\n2. Start Set 2\n3. Start Set 3\n4. Start Set 4\n5. Exit\nChoose: ");
        if(scanf("%d",&choice)!=1){ printf("Invalid input.\n"); while(getchar()!='\n'); continue; } getchar();

        if(choice>=1 && choice<=4){ int set=choice-1; if(P.completed[set]) printf("\n? Already completed today!\n"); else startQuiz(set); }
        else if(choice==5){ printf("Thank you!\n"); return; }
        else printf("Invalid Choice!\n");
    }
}

void login(){
    char entered[64];
    printf("Enter Username: "); if(scanf("%63s",entered)!=1) strcpy(entered,"guest");
    while(!isValidUsername(entered)){ printf("Invalid username! Only A-Z,a-z,0-9: "); scanf("%63s",entered); }
    strncpy(P.username,entered,sizeof(P.username)-1); P.username[sizeof(P.username)-1]='\0';
    getchar();
}

/* ---------- MAIN ---------- */
int main(){
    srand((unsigned int)time(NULL));
    memset(&P,0,sizeof(P)); P.lastSet=-1; P.lastIndex=0; P.lastScore=0;
    loadProgress();
    login();
    saveProgress();

    time_t t=time(NULL); struct tm *tm=localtime(&t);
    char today[20]; sprintf(today,"%02d-%02d-%04d",tm->tm_mday,tm->tm_mon+1,tm->tm_year+1900);
    if(strcmp(P.lastDate,today)!=0){ memset(P.completed,0,sizeof(P.completed)); memset(P.highscore,0,sizeof(P.highscore)); strcpy(P.lastDate,today); saveProgress(); printf("\n? New day — daily progress reset!\n"); }

    dashboard();
    return 0;
}
