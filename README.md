# Airline Reservation & Fleet Management System

[![CI](https://github.com/SameeulKhondokerJisan/airline-reservation-fleet-management-system/actions/workflows/ci.yml/badge.svg)](https://github.com/SameeulKhondokerJisan/airline-reservation-fleet-management-system/actions/workflows/ci.yml)

## Overview
The Airline Reservation & Fleet Management System is a console-based application written in C that simulates key airline operations such as flight management, passenger booking, aircraft tracking, and revenue analytics.

The system includes authentication, activity logging, and file-based data storage to maintain airline records and booking information.

## Features

### Authentication System
- Admin login with username and password
- Passwords stored as djb2 hashes (a simple teaching hash, not secure for real credentials)
- Automatic admin account initialization

### Flight Management
- Add new flights
- View available flights
- Track seat availability and ticket pricing

### Passenger Booking
- Book seats on available flights
- Automatically update available seats
- Store booking records with passenger details

### Aircraft Management
- Add aircraft information
- Track aircraft capacity and maintenance costs

### Revenue Analytics
The system analyzes booking data and generates statistics including:
- Average fare
- Variance
- Standard deviation

### Activity Logging
All important system operations are recorded in a log file including:
- Admin login
- Flight creation
- Flight booking
- Analytics generation
- System exit

## Technologies Used
- C Programming Language
- Standard C Libraries
- File-based persistent storage

## System Data Files

| File | Purpose |
|-----|-----|
| flights.dat | Flight records |
| bookings.dat | Passenger booking records |
| aircrafts.dat | Aircraft fleet data |
| airline_users.dat | User authentication data |
| airline_logs.txt | System activity logs |

## Build and run

Needs a C compiler (gcc or clang) and make.

```bash
make            # builds ./airline_management_system with -std=c11 -Wall -Wextra -Wpedantic
./airline_management_system
make test       # smoke test: wrong password, invalid menu input, normal exit, CRLF input, overlong entry
```

Without make: `gcc -std=c11 -O2 airline_management_system.c -o airline_management_system -lm`. The program creates its `.dat` data files and its log file on first run.

Every entry is read as a whole line and checked, so typing a letter where a number is expected asks again instead of looping forever. An entry longer than its field is refused and asked for again instead of being cut short, and input with Windows line endings works. GitHub Actions builds the program with gcc and clang, with warnings treated as errors, and runs the smoke test on every push and pull request.

## Project Report

Design and feature walkthrough: [docs/ARFMS-project-report.pdf](docs/ARFMS-project-report.pdf)

## Default Admin Login

When the program runs for the first time, a default admin account is created.

Username: admin  
Password: admin123

The password is stored as a djb2 hash, which is fine for a classroom exercise but not for real accounts; change the default password before using the program with real data.

## Program Menu

1. Add Flight  
2. View Flights  
3. Book Flight  
4. Add Aircraft  
5. Revenue Analytics  
6. Exit

## Learning Objectives

This project demonstrates:

- File handling in C
- Data structures
- Authentication using hashing
- Logging systems
- Airline booking simulation
- Basic statistical analysis
- Console-based management systems

## Author
Jisan
