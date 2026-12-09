#include <stdio.h>
#include <limits.h>
#include <errno.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <math.h>


/* ===================== INPUT HELPERS ===================== */
/* Every read takes one whole line, so a wrong entry cannot leave text behind for the next prompt.
   A line longer than the field is refused and asked for again, never cut short and saved.
   Windows line endings (\r\n) are accepted. At the end of input (Ctrl+D, or a closed pipe)
   the program exits instead of looping. */

static void read_line(char *buf, size_t size) {
    for (;;) {
        if (!fgets(buf, (int)size, stdin)) {
            printf("\n");
            exit(EXIT_SUCCESS);
        }
        size_t len = strcspn(buf, "\n");
        int too_long = 0;
        if (buf[len] == '\n') {
            buf[len] = '\0';
        } else {
            /* The buffer filled up: the line fits only if its end comes next. */
            int c = getchar();
            if (c == '\r') {
                c = getchar();
            }
            if (c != '\n' && c != EOF) {
                too_long = 1;
                while ((c = getchar()) != '\n' && c != EOF) {
                }
            }
        }
        len = strlen(buf);
        if (len > 0 && buf[len - 1] == '\r') {
            buf[len - 1] = '\0';
        }
        if (!too_long) {
            return;
        }
        printf("Too long (at most %lu characters). Try again: ", (unsigned long)(size - 1));
    }
}

static void read_int(int *out) {
    char buf[64];
    for (;;) {
        char *end;
        read_line(buf, sizeof(buf));
        errno = 0;
        long v = strtol(buf, &end, 10);
        while (*end == ' ' || *end == '\t') end++;
        if (end != buf && *end == '\0' && errno == 0 && v >= INT_MIN && v <= INT_MAX) {
            *out = (int)v;
            return;
        }
        printf("Please enter a whole number: ");
    }
}

static void read_float(float *out) {
    char buf[64];
    for (;;) {
        char *end;
        read_line(buf, sizeof(buf));
        errno = 0;
        float v = strtof(buf, &end);
        while (*end == ' ' || *end == '\t') end++;
        if (end != buf && *end == '\0' && errno == 0) {
            *out = v;
            return;
        }
        printf("Please enter a number: ");
    }
}

/* =========================================================
   AIRLINE RESERVATION & FLEET MANAGEMENT SYSTEM
   ========================================================= */

typedef struct {
    int id;
    char username[30];
    unsigned long password_hash;
} User;

typedef struct {
    int flight_id;
    char origin[50];
    char destination[50];
    int total_seats;
    int available_seats;
    float ticket_price;
} Flight;

typedef struct {
    int booking_id;
    int flight_id;
    char passenger_name[50];
    int seats_booked;
    float total_fare;
    char timestamp[30];
} Booking;

typedef struct {
    int aircraft_id;
    char model[50];
    int capacity;
    float maintenance_cost;
} Aircraft;

/* ===================== UTILITIES ===================== */

unsigned long hashPassword(const char *str) {
    unsigned long hash = 5381;
    int c;
    while ((c = *str++))
        hash = ((hash << 5) + hash) + c;
    return hash;
}

void logActivity(const char *msg) {
    FILE *fp = fopen("airline_logs.txt", "a");
    if (!fp) return;
    time_t now = time(NULL);
    fprintf(fp, "%s - %s\n", ctime(&now), msg);
    fprintf(fp, "--------------------------------\n");
    fclose(fp);
}

/* ===================== AUTH ===================== */

void initializeAdmin(void) {
    FILE *fp = fopen("airline_users.dat", "rb");
    if (fp) { fclose(fp); return; }

    fp = fopen("airline_users.dat", "wb");

    if (!fp) {

        perror("Cannot create airline_users.dat");

        exit(EXIT_FAILURE);

    }
    User admin = {1, "admin", hashPassword("admin123")};
    fwrite(&admin, sizeof(User), 1, fp);
    fclose(fp);
}

int login(void) {
    char username[30], password[30];
    unsigned long hash;
    User u;

    printf("Username: ");
    read_line(username, sizeof(username));
    printf("Password: ");
    read_line(password, sizeof(password));

    hash = hashPassword(password);

    FILE *fp = fopen("airline_users.dat", "rb");
    if (!fp) return 0;

    while (fread(&u, sizeof(User), 1, fp)) {
        if (strcmp(u.username, username) == 0 && u.password_hash == hash) {
            fclose(fp);
            logActivity("Admin login successful.");
            return 1;
        }
    }

    fclose(fp);
    printf("Invalid credentials.\n");
    return 0;
}

/* ===================== FLIGHT ===================== */

void addFlight(void) {
    FILE *fp = fopen("flights.dat", "ab");
    if (!fp) return;

    Flight f;
    printf("Flight ID: "); read_int(&f.flight_id);
    printf("Origin: "); read_line(f.origin, sizeof(f.origin));
    printf("Destination: "); read_line(f.destination, sizeof(f.destination));
    printf("Total Seats: "); read_int(&f.total_seats);
    printf("Ticket Price: "); read_float(&f.ticket_price);

    f.available_seats = f.total_seats;

    fwrite(&f, sizeof(Flight), 1, fp);
    fclose(fp);
    logActivity("Flight added.");
}

void viewFlights(void) {
    FILE *fp = fopen("flights.dat", "rb");
    if (!fp) return;

    Flight f;
    printf("\n--- Flights ---\n");
    while (fread(&f, sizeof(Flight), 1, fp)) {
        printf("ID:%d | %s -> %s | Seats:%d | Price:%.2f\n",
               f.flight_id, f.origin, f.destination,
               f.available_seats, f.ticket_price);
    }
    fclose(fp);
}

/* ===================== BOOKING ===================== */

void bookFlight(void) {
    FILE *ffp = fopen("flights.dat", "rb+");
    FILE *bfp = fopen("bookings.dat", "ab");
    if (!ffp || !bfp) {
        if (ffp) fclose(ffp);
        if (bfp) fclose(bfp);
        printf("Could not open the data files.\n");
        return;
    }

    int id, seats;
    Flight f;

    printf("Flight ID: "); read_int(&id);
    printf("Passenger Name: ");
    char name[50];
    read_line(name, sizeof(name));
    printf("Seats to Book: "); read_int(&seats);

    while (fread(&f, sizeof(Flight), 1, ffp)) {
        if (f.flight_id == id) {
            if (f.available_seats >= seats) {
                f.available_seats -= seats;
                fseek(ffp, -sizeof(Flight), SEEK_CUR);
                fwrite(&f, sizeof(Flight), 1, ffp);

                Booking b;
                b.booking_id = rand() % 100000;
                b.flight_id = id;
                snprintf(b.passenger_name, sizeof(b.passenger_name), "%s", name);
                b.seats_booked = seats;
                b.total_fare = seats * f.ticket_price;
                snprintf(b.timestamp, sizeof(b.timestamp), "%s", ctime(&(time_t){time(NULL)}));

                fwrite(&b, sizeof(Booking), 1, bfp);
                printf("Booking successful. Total Fare: %.2f\n", b.total_fare);
                logActivity("Flight booked.");
            } else {
                printf("Not enough seats available.\n");
            }
            break;
        }
    }

    fclose(ffp);
    fclose(bfp);
}

/* ===================== AIRCRAFT ===================== */

void addAircraft(void) {
    FILE *fp = fopen("aircrafts.dat", "ab");
    if (!fp) return;

    Aircraft a;
    printf("Aircraft ID: "); read_int(&a.aircraft_id);
    printf("Model: "); read_line(a.model, sizeof(a.model));
    printf("Capacity: "); read_int(&a.capacity);
    printf("Maintenance Cost: "); read_float(&a.maintenance_cost);

    fwrite(&a, sizeof(Aircraft), 1, fp);
    fclose(fp);
    logActivity("Aircraft added.");
}

/* ===================== ANALYTICS ===================== */

void revenueAnalytics(void) {
    FILE *fp = fopen("bookings.dat", "rb");
    if (!fp) return;

    Booking b;
    float arr[500];
    int n = 0;

    while (fread(&b, sizeof(Booking), 1, fp) && n < 500) {
        arr[n++] = b.total_fare;
    }
    fclose(fp);

    if (n == 0) {
        printf("No booking data.\n");
        return;
    }

    float sum = 0;
    for (int i = 0; i < n; i++) sum += arr[i];
    float mean = sum / n;

    float variance = 0;
    for (int i = 0; i < n; i++)
        variance += pow(arr[i] - mean, 2);
    variance /= n;

    float std = sqrt(variance);

    printf("\n--- Revenue Analytics ---\n");
    printf("Total Bookings: %d\n", n);
    printf("Average Fare: %.2f\n", mean);
    printf("Variance: %.2f\n", variance);
    printf("Standard Deviation: %.2f\n", std);

    logActivity("Revenue analytics generated.");
}

/* ===================== MAIN ===================== */

int main(void) {
    initializeAdmin();

    printf("=== AIRLINE MANAGEMENT SYSTEM ===\n");

    if (!login()) return 0;

    int choice;

    while (1) {
        printf("\n1.Add Flight\n");
        printf("2.View Flights\n");
        printf("3.Book Flight\n");
        printf("4.Add Aircraft\n");
        printf("5.Revenue Analytics\n");
        printf("6.Exit\n");
        printf("Choice: ");
        read_int(&choice);

        switch (choice) {
            case 1: addFlight(); break;
            case 2: viewFlights(); break;
            case 3: bookFlight(); break;
            case 4: addAircraft(); break;
            case 5: revenueAnalytics(); break;
            case 6:
                logActivity("System exited.");
                exit(0);
            default:
                printf("Invalid choice.\n");
        }
    }

    return 0;
}
