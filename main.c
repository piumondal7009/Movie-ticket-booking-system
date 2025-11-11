// ==========================
// Movie Ticket Management System (Console, C)
// Single-file implementation: main.c
// Features: Movies & shows, 8x12 seat map, multi-seat booking,
// cancel by Ticket ID, ticket lookup, sales report, save/load (binary).
// ==========================

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// ---------- Config ----------
#define MAX_MOVIES 8
#define MAX_SHOWS  4
#define ROWS 8
#define COLS 12
#define TITLE_LEN 48
#define TIME_LEN 8

// Ticket ID encoding = MM S RR CCC  (packed as integer)
// MM = movie (0..99), S = show (0..9), RR = row (0..99), CCC = col (0..999)
#define TICKET_ID(m,s,r,c)   ((m)*1000000 + (s)*100000 + (r)*1000 + (c))
#define TICKET_M(id)         ((id) / 1000000)
#define TICKET_S(id)         (((id) / 100000) % 10)
#define TICKET_R(id)         (((id) / 1000) % 100)
#define TICKET_C(id)         ((id) % 1000)

// ---------- Data Structures ----------
typedef struct {
    char time[TIME_LEN];                 // "10:30"
    int  price;                          // per-seat price
    unsigned char seats[ROWS][COLS];     // 0=free, 1=booked
} Show;

typedef struct {
    char title[TITLE_LEN];
    Show shows[MAX_SHOWS];
} Movie;

typedef struct {
    Movie movies[MAX_MOVIES];
    int   movie_count;
} SystemState;

// ---------- Utility ----------
static void clear_stdin_line(void){
    int ch; while((ch=getchar())!='\n' && ch!=EOF){}
}

static int read_int_range(const char *prompt, int lo, int hi){
    int x;
    while(1){
        if(prompt && *prompt) printf("%s", prompt);
        if(scanf("%d",&x)!=1){ clear_stdin_line(); continue; }
        clear_stdin_line();
        if(x<lo || x>hi){
            printf("Enter a value in [%d..%d]\n", lo, hi);
            continue;
        }
        return x;
    }
}

static void press_enter(void){
    printf("\nPress ENTER to continue...");
    fflush(stdout);
    clear_stdin_line();
}

// ---------- Initialization ----------
static void init_data(SystemState *st){
    st->movie_count = 6;
    const char *names[] = { "Jawan", "3 Idiots", "Dune: Part Two", "Inside Out 2", "Pathaan", "KGF 2" };
    const char *times[MAX_SHOWS] = { "10:30", "13:15", "16:45", "20:10" };
    const int base_prices[MAX_SHOWS] = { 180, 220, 250, 300 };

    for(int m=0;m<st->movie_count;++m){
        strncpy(st->movies[m].title, names[m], TITLE_LEN-1);
        st->movies[m].title[TITLE_LEN-1] = '\0';
        for(int s=0;s<MAX_SHOWS;++s){
            strncpy(st->movies[m].shows[s].time, times[s], TIME_LEN-1);
            st->movies[m].shows[s].time[TIME_LEN-1] = '\0';
            st->movies[m].shows[s].price = base_prices[s];
            for(int r=0;r<ROWS;++r)
                for(int c=0;c<COLS;++c)
                    st->movies[m].shows[s].seats[r][c] = 0;
        }
    }
}

// ---------- Display ----------
static void list_movies(const SystemState *st){
    printf("\n=== Movies & Shows ===\n");
    for(int i=0;i<st->movie_count;++i){
        printf("%d) %s\n", i, st->movies[i].title);
        for(int s=0;s<MAX_SHOWS;++s){
            printf("   Show %d: %s | Price: ₹%d\n",
                   s, st->movies[i].shows[s].time, st->movies[i].shows[s].price);
        }
    }
}

static void show_seat_map(const Show *sh){
    printf("\nSeat Map (□=Free, X=Booked)\n     ");
    for(int c=0;c<COLS;++c) printf("%02d ", c);
    printf("\n");
    for(int r=0;r<ROWS;++r){
        printf("R%02d: ", r);
        for(int c=0;c<COLS;++c){
            printf("%s ", sh->seats[r][c] ? " X" : " □");
        }
        printf("\n");
    }
}

// ---------- Booking / Cancellation / Lookup ----------
static int book_one(SystemState *st, int m, int s, int r, int c){
    if(m<0||m>=st->movie_count||s<0||s>=MAX_SHOWS||r<0||r>=ROWS||c<0||c>=COLS) return -1;
    Show *sh = &st->movies[m].shows[s];
    if(sh->seats[r][c]) return -2; // already booked
    sh->seats[r][c] = 1;
    return TICKET_ID(m,s,r,c);
}

static void book_seats(SystemState *st){
    list_movies(st);
    int m = read_int_range("\nSelect movie index: ", 0, st->movie_count-1);
    int s = read_int_range("Select show index: ", 0, MAX_SHOWS-1);

    Show *sh = &st->movies[m].shows[s];
    show_seat_map(sh);

    int count = read_int_range("How many seats to book? (1..10): ", 1, 10);
    for(int i=0;i<count;++i){
        printf("\nSeat #%d\n", i+1);
        int r = read_int_range("Row (0..7): ", 0, ROWS-1);
        int c = read_int_range("Col (0..11): ", 0, COLS-1);
        int rc = book_one(st, m, s, r, c);
        if(rc>=0)
            printf("✅ Booked R%02d C%02d | Ticket ID: %07d | Price: ₹%d\n", r, c, rc, sh->price);
        else if(rc==-2)
            printf("⚠ Seat R%02d C%02d already booked. Skipped.\n", r, c);
        else
            printf("❌ Invalid input.\n");
    }
}

static void cancel_ticket(SystemState *st){
    int id = read_int_range("Enter Ticket ID to cancel: ", 0, 99999999);
    int m = TICKET_M(id), s = TICKET_S(id), r = TICKET_R(id), c = TICKET_C(id);
    if(m<0||m>=st->movie_count||s<0||s>=MAX_SHOWS||r<0||r>=ROWS||c<0||c>=COLS){
        printf("Invalid Ticket ID.\n");
        return;
    }
    Show *sh = &st->movies[m].shows[s];
    if(!sh->seats[r][c]){
        printf("This seat is not currently booked.\n");
        return;
    }
    sh->seats[r][c] = 0;
    printf("✅ Cancellation successful for %s | %s | Seat R%02d C%02d\n",
           st->movies[m].title, sh->time, r, c);
}

static void find_ticket(const SystemState *st){
    int id = read_int_range("Enter Ticket ID to check: ", 0, 99999999);
    int m = TICKET_M(id), s = TICKET_S(id), r = TICKET_R(id), c = TICKET_C(id);
    if(m<0||m>=st->movie_count||s<0||s>=MAX_SHOWS||r<0||r>=ROWS||c<0||c>=COLS){
        printf("Invalid Ticket ID.\n");
        return;
    }
    const Show *sh = &st->movies[m].shows[s];
    printf("Ticket refers to: Movie='%s' | Show=%s | Seat R%02d C%02d | Status: %s\n",
           st->movies[m].title, sh->time, r, c, sh->seats[r][c] ? "BOOKED" : "FREE");
}

// ---------- Reports ----------
static void sales_report(const SystemState *st){
    printf("\n=== Sales Report ===\n");
    int grand_total = 0;
    for(int m=0;m<st->movie_count;++m){
        printf("\nMovie: %s\n", st->movies[m].title);
        for(int s=0;s<MAX_SHOWS;++s){
            int booked = 0;
            for(int r=0;r<ROWS;++r)
                for(int c=0;c<COLS;++c)
                    if(st->movies[m].shows[s].seats[r][c]) ++booked;
            int revenue = booked * st->movies[m].shows[s].price;
            grand_total += revenue;
            printf("  Show %d (%s): booked=%d, revenue=₹%d\n",
                   s, st->movies[m].shows[s].time, booked, revenue);
        }
    }
    printf("\nTotal Revenue: ₹%d\n", grand_total);
}

// ---------- Persistence ----------
static void save_to_file(const SystemState *st, const char *path){
    FILE *f = fopen(path, "wb");
    if(!f){ perror("fopen"); return; }
    fwrite(&st->movie_count, sizeof(int), 1, f);
    fwrite(st->movies, sizeof(Movie), st->movie_count, f);
    fclose(f);
    printf("State saved to %s\n", path);
}

static void load_from_file(SystemState *st, const char *path){
    FILE *f = fopen(path, "rb");
    if(!f){ init_data(st); return; }
    int count=0;
    if(fread(&count,sizeof(int),1,f)!=1 || count<1 || count>MAX_MOVIES){
        fclose(f); init_data(st); return;
    }
    st->movie_count = count;
    if(fread(st->movies,sizeof(Movie),st->movie_count,f)!=(size_t)st->movie_count){
        fclose(f); init_data(st); return;
    }
    fclose(f);
}

// ---------- Menu ----------
static void print_menu(void){
    printf("\n==== Movie Ticket Management (Console, C) ====\n");
    printf("1) List movies & shows\n");
    printf("2) Show seat map\n");
    printf("3) Book seats (multi)\n");
    printf("4) Cancel by Ticket ID\n");
    printf("5) Find ticket (status)\n");
    printf("6) Sales report\n");
    printf("7) Save\n");
    printf("8) Exit\n");
}

int main(void){
    SystemState st;
    load_from_file(&st, "tickets.dat");

    while(1){
        print_menu();
        int choice = read_int_range("Choose: ", 1, 8);

        if(choice==1){
            list_movies(&st);
            press_enter();
        } else if(choice==2){
            list_movies(&st);
            int m = read_int_range("\nSelect movie index: ", 0, st.movie_count-1);
            int s = read_int_range("Select show index: ", 0, MAX_SHOWS-1);
            show_seat_map(&st.movies[m].shows[s]);
            press_enter();
        } else if(choice==3){
            book_seats(&st);
            press_enter();
        } else if(choice==4){
            cancel_ticket(&st);
            press_enter();
        } else if(choice==5){
            find_ticket(&st);
            press_enter();
        } else if(choice==6){
            sales_report(&st);
            press_enter();
        } else if(choice==7){
            save_to_file(&st, "tickets.dat");
            press_enter();
        } else if(choice==8){
            save_to_file(&st, "tickets.dat");
            printf("Goodbye!\n");
            break;
        }
    }
    return 0;
}
