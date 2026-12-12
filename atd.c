#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <math.h>
#include <errno.h>
#include <ctype.h>
#include <stdint.h>

#include "shell.h"

#define ATD_MAX_RECORDS 1000000U
#define ATD_LINE_SIZE 512
#define ATD_OUTPUT_FILE "atdOut.txt"

/*
 * process() and main() use scanf() to read commands.  When a processing
 * function starts, discard the remainder of that command line so that the
 * following fgets() reads the user's next response, not the pending newline.
 */
static void discard_pending_command_line(void)
{
    int ch;

    do {
        ch = getchar();
    } while (ch != '\n' && ch != EOF);
}

/* Returns 1 for a line, 0 for EOF, and -1 for an overlong line. */
static int read_line(FILE *stream, char *buffer, size_t size)
{
    size_t length;

    if (fgets(buffer, (int)size, stream) == NULL)
        return 0;

    length = strlen(buffer);

    if (length > 0U && buffer[length - 1U] == '\n') {
        buffer[--length] = '\0';
    } else if (!feof(stream)) {
        int ch;

        do {
            ch = fgetc(stream);
        } while (ch != '\n' && ch != EOF);

        return -1;
    }

    if (length > 0U && buffer[length - 1U] == '\r')
        buffer[length - 1U] = '\0';

    return 1;
}

/* Parse exactly 'columns' finite floating-point values. */
static int parse_record(const char *line, int columns, double values[2])
{
    const char *position = line;
    int column;

    for (column = 0; column < columns; ++column) {
        char *end;

        while (isspace((unsigned char)*position))
            ++position;

        if (*position == '\0')
            return 0;

        errno = 0;
        values[column] = strtod(position, &end);

        if (end == position || errno == ERANGE || !isfinite(values[column]))
            return 0;

        position = end;

        if (column + 1 < columns) {
            if (!isspace((unsigned char)*position))
                return 0;
        }
    }

    while (isspace((unsigned char)*position))
        ++position;

    return *position == '\0';
}

static int append_record(double (**data)[2], size_t *count,
                         size_t *capacity, const double values[2])
{
    double (*temporary)[2];
    size_t new_capacity;

    if (*count >= ATD_MAX_RECORDS)
        return 0;

    if (*count == *capacity) {
        new_capacity = (*capacity == 0U) ? 64U : *capacity * 2U;

        if (new_capacity > ATD_MAX_RECORDS)
            new_capacity = ATD_MAX_RECORDS;

        if (new_capacity > SIZE_MAX / sizeof **data)
            return 0;

        temporary = realloc(*data, new_capacity * sizeof **data);
        if (temporary == NULL)
            return 0;

        *data = temporary;
        *capacity = new_capacity;
    }

    (*data)[*count][0] = values[0];
    (*data)[*count][1] = values[1];
    ++(*count);

    return 1;
}

static int is_output_filename(const char *path)
{
    const char *base = strrchr(path, '/');

    base = (base == NULL) ? path : base + 1;
    return strcmp(base, ATD_OUTPUT_FILE) == 0;
}

/*
 * Shared loader for the first two processing functions.
 * columns == 1: one value per line.
 * columns == 2: two values per line.
 * Manual input ends when the user enters END.
 */
static int load_data(const char *title, int columns,
                     double (**data)[2], size_t *count)
{
    char line[ATD_LINE_SIZE];
    char filename[ATD_LINE_SIZE];
    double values[2] = {0.0, 0.0};
    size_t capacity = 0U;
    size_t records = 0U;
    int mode;

    *data = NULL;
    *count = 0U;

    printf("\n========== %s ==========\n", title);
    printf("1. manual_input\n");
    printf("2. file_input\n");

    for (;;) {
        int status;

        printf("Select input mode: ");
        fflush(stdout);
        status = read_line(stdin, line, sizeof line);

        if (status != 1) {
            printf("Unable to read input mode.\n");
            goto failure;
        }

        if (strcmp(line, "1") == 0 || strcmp(line, "manual_input") == 0) {
            mode = 1;
            break;
        }

        if (strcmp(line, "2") == 0 || strcmp(line, "file_input") == 0) {
            mode = 2;
            break;
        }

        printf("Invalid mode. Enter 1 or 2.\n");
    }

    if (mode == 1) {
        printf("Enter %d value(s) separated by spaces per line.\n", columns);
        printf("Enter END on a separate line when finished.\n");

        for (;;) {
            int status;

            printf("data > ");
            fflush(stdout);
            status = read_line(stdin, line, sizeof line);

            if (status == 0) {
                printf("Input ended before END was entered.\n");
                goto failure;
            }
            if (status < 0) {
                printf("Input line is too long. Please try again.\n");
                continue;
            }

            if (strcmp(line, "END") == 0 || strcmp(line, "end") == 0)
                break;

            if (line[0] == '\0')
                continue;

            if (!parse_record(line, columns, values)) {
                printf("Invalid record. Please enter it again.\n");
                continue;
            }

            if (!append_record(data, &records, &capacity, values)) {
                printf("Record limit reached or memory allocation failed.\n");
                goto failure;
            }
        }
    } else {
        FILE *input;
        int status;

        printf("Input filename: ");
        fflush(stdout);
        status = read_line(stdin, filename, sizeof filename);

        if (status != 1 || filename[0] == '\0' || is_output_filename(filename)) {
            printf("Invalid input filename.\n");
            goto failure;
        }

        input = fopen(filename, "r");
        if (input == NULL) {
            perror("Could not open input file");
            goto failure;
        }

        for (;;) {
            status = read_line(input, line, sizeof line);

            if (status == 0)
                break;

            if (status < 0) {
                printf("Input file contains an overlong line.\n");
                fclose(input);
                goto failure;
            }

            if (line[0] == '\0')
                continue;

            if (!parse_record(line, columns, values)) {
                printf("Invalid record in input file: %s\n", line);
                fclose(input);
                goto failure;
            }

            if (!append_record(data, &records, &capacity, values)) {
                printf("Record limit reached or memory allocation failed.\n");
                fclose(input);
                goto failure;
            }
        }

        if (ferror(input)) {
            printf("Error while reading input file.\n");
            fclose(input);
            goto failure;
        }

        if (fclose(input) != 0) {
            printf("Could not close input file cleanly.\n");
            goto failure;
        }
    }

    if (records == 0U) {
        printf("No data records were supplied.\n");
        goto failure;
    }

    *count = records;
    printf("Loaded %zu record(s).\n", records);
    return 1;

failure:
    free(*data);
    *data = NULL;
    *count = 0U;
    return 0;
}

static FILE *open_output(const char *title)
{
    FILE *output = fopen(ATD_OUTPUT_FILE, "a");

    if (output == NULL) {
        perror("Could not open output file");
        return NULL;
    }

    if (fprintf(output, "\n========== %s ==========\n", title) < 0) {
        printf("Could not write output header.\n");
        fclose(output);
        return NULL;
    }

    return output;
}

static void close_output(FILE *output)
{
    if (output == NULL)
        return;

    if (ferror(output))
        printf("Warning: an output write error occurred.\n");

    if (fclose(output) != 0)
        printf("Warning: output file could not be closed cleanly.\n");
}

/* ---------- 1. TIME SERIES DATA ---------- */

void time_series_data(void)
{
    double (*data)[2] = NULL;
    size_t count = 0U;
    size_t i;
    size_t window;
    char line[ATD_LINE_SIZE];
    char *end;
    long parsed_window;
    double minimum;
    double maximum;
    long double mean = 0.0L;
    long double moving_mean = 0.0L;
    FILE *output;

    discard_pending_command_line();

    if (!load_data("TIME SERIES DATA", 2, &data, &count))
        return;

    for (i = 1U; i < count; ++i) {
        if (data[i][0] <= data[i - 1U][0]) {
            printf("Timestamp values must be strictly increasing.\n");
            free(data);
            return;
        }
    }

    for (;;) {
        printf("Moving-average window (1-%zu): ", count);
        fflush(stdout);

        if (read_line(stdin, line, sizeof line) != 1) {
            printf("Could not read window size.\n");
            free(data);
            return;
        }

        errno = 0;
        parsed_window = strtol(line, &end, 10);
        while (isspace((unsigned char)*end))
            ++end;

        if (errno != ERANGE && end != line && *end == '\0' &&
            parsed_window >= 1 && (unsigned long)parsed_window <= count)
            break;

        printf("Invalid window size. Please try again.\n");
    }

    window = (size_t)parsed_window;
    minimum = data[0][1];
    maximum = data[0][1];

    /* Calculate a stable running mean for the complete time series. */
    for (i = 0U; i < count; ++i) {
        long double divisor = (long double)(i + 1U);
        mean = mean * ((divisor - 1.0L) / divisor) +
               (long double)data[i][1] / divisor;

        if (data[i][1] < minimum)
            minimum = data[i][1];
        if (data[i][1] > maximum)
            maximum = data[i][1];
    }

    output = open_output("TIME SERIES DATA");
    if (output == NULL) {
        free(data);
        return;
    }

    if (fprintf(output, "Timestamp Value MovingAverage\n") < 0) {
        printf("Output write error.\n");
        close_output(output);
        free(data);
        return;
    }

    /* O(n) moving average; initial windows use available samples. */
    for (i = 0U; i < count; ++i) {
        if (i < window) {
            long double divisor = (long double)(i + 1U);
            moving_mean = moving_mean * ((divisor - 1.0L) / divisor) +
                          (long double)data[i][1] / divisor;
        } else {
            long double w = (long double)window;
            moving_mean = (moving_mean -
                           (long double)data[i - window][1] / w) +
                          (long double)data[i][1] / w;
        }

        if (!isfinite(moving_mean) ||
            fprintf(output, "%.17g %.17g %.17Lg\n",
                    data[i][0], data[i][1], moving_mean) < 0) {
            printf("Numerical or output error during moving-average processing.\n");
            close_output(output);
            free(data);
            return;
        }

    }

    if (fprintf(output,
                "Mean: %.17Lg\nMinimum: %.17g\nMaximum: %.17g\n",
                mean, minimum, maximum) < 0)
        printf("Output write error.\n");

    close_output(output);
    printf("Time-series processing completed. Output: %s\n", ATD_OUTPUT_FILE);
    free(data);
}

/* ---------- 2. SIGNAL DATA ---------- */

void signal_data(void)
{
    double (*data)[2] = NULL;
    size_t count = 0U;
    size_t i;
    double minimum;
    double maximum;
    long double mean = 0.0L;
    long double scale = 0.0L;
    long double sum_squares = 1.0L;
    long double rms;
    FILE *output;

    discard_pending_command_line();

    if (!load_data("SIGNAL DATA", 1, &data, &count))
        return;

    minimum = data[0][0];
    maximum = data[0][0];

    /* Welford-style running mean and scaled sum-of-squares for RMS. */
    for (i = 0U; i < count; ++i) {
        long double x = (long double)data[i][0];
        long double divisor = (long double)(i + 1U);
        long double absolute_x = fabsl(x);

        mean = mean * ((divisor - 1.0L) / divisor) + x / divisor;

        if (data[i][0] < minimum)
            minimum = data[i][0];
        if (data[i][0] > maximum)
            maximum = data[i][0];

        if (absolute_x != 0.0L) {
            if (scale < absolute_x) {
                long double ratio = scale / absolute_x;
                sum_squares = 1.0L + sum_squares * ratio * ratio;
                scale = absolute_x;
            } else {
                long double ratio = absolute_x / scale;
                sum_squares += ratio * ratio;
            }
        }
    }

    rms = (scale == 0.0L)
        ? 0.0L
        : scale * sqrtl(sum_squares / (long double)count);

    if (!isfinite(mean) || !isfinite(rms)) {
        printf("Numerical range exceeded while calculating signal statistics.\n");
        free(data);
        return;
    }

    output = open_output("SIGNAL DATA");
    if (output == NULL) {
        free(data);
        return;
    }

    if (fprintf(output,
                "Samples: %zu\nMean: %.17Lg\nMinimum: %.17g\n"
                "Maximum: %.17g\nRMS: %.17Lg\n",
                count, mean, minimum, maximum, rms) < 0)
        printf("Output write error.\n");

    close_output(output);
    printf("Signal processing completed. Output: %s\n", ATD_OUTPUT_FILE);
    free(data);
}

/* ---------- Remaining functions: next implementation stage ---------- */




static int compare_numbers(const void *a, const void *b)
{
    double x = *(const double *)a;
    double y = *(const double *)b;

    return (x > y) - (x < y);
}

void numerical_dataset(void)
{
    double (*data)[2] = NULL;
    double *sorted = NULL;

    size_t count = 0U;
    size_t i;

    double minimum;
    double maximum;
    long double mean = 0.0L;
    long double scale = 0.0L;
    long double sum_squares = 1.0L;
    long double stddev;
    long double median;
    long double range;

    FILE *output;

    discard_pending_command_line();

    if (!load_data("NUMERICAL DATASET", 1, &data, &count))
        return;

    if (count > SIZE_MAX / sizeof *sorted) {
        printf("Dataset is too large.\n");
        free(data);
        return;
    }

    sorted = malloc(count * sizeof *sorted);

    if (sorted == NULL) {
        printf("Memory allocation failed.\n");
        free(data);
        return;
    }

    minimum = data[0][0];
    maximum = data[0][0];

    for (i = 0U; i < count; ++i) {
        long double x = (long double)data[i][0];
        long double divisor = (long double)(i + 1U);

        mean = mean * ((divisor - 1.0L) / divisor)
               + x / divisor;

        sorted[i] = data[i][0];

        if (data[i][0] < minimum)
            minimum = data[i][0];

        if (data[i][0] > maximum)
            maximum = data[i][0];
    }

    qsort(sorted, count, sizeof *sorted, compare_numbers);

    if (count % 2U == 0U) {
        median = (long double)sorted[count / 2U - 1U] / 2.0L
                 + (long double)sorted[count / 2U] / 2.0L;
    } else {
        median = (long double)sorted[count / 2U];
    }

    range = (long double)maximum - (long double)minimum;

    /*
     * Scaled sum of squared deviations.
     * This reduces the chance of overflow during variance calculation.
     */
    for (i = 0U; i < count; ++i) {
        long double deviation =
            fabsl((long double)data[i][0] - mean);

        if (!isfinite(deviation)) {
            printf("Numerical range exceeded during statistics.\n");
            free(sorted);
            free(data);
            return;
        }

        if (deviation != 0.0L) {
            if (scale < deviation) {
                long double ratio = scale / deviation;
                sum_squares = 1.0L +
                              sum_squares * ratio * ratio;
                scale = deviation;
            } else {
                long double ratio = deviation / scale;
                sum_squares += ratio * ratio;
            }
        }
    }

    stddev = (scale == 0.0L)
        ? 0.0L
        : scale * sqrtl(sum_squares / (long double)count);

    if (!isfinite(mean) || !isfinite(median) ||
        !isfinite(range) || !isfinite(stddev)) {
        printf("Numerical range exceeded during statistics.\n");
        free(sorted);
        free(data);
        return;
    }

    output = open_output("NUMERICAL DATASET");

    if (output == NULL) {
        free(sorted);
        free(data);
        return;
    }

    if (fprintf(output,
                "Samples: %zu\n"
                "Mean: %.17Lg\n"
                "Minimum: %.17g\n"
                "Maximum: %.17g\n"
                "Median: %.17Lg\n"
                "Range: %.17Lg\n"
                "Population Standard Deviation: %.17Lg\n",
                count, mean, minimum, maximum,
                median, range, stddev) < 0)
        printf("Output write error.\n");

    if (fprintf(output, "\nSorted Dataset:\n") < 0) {
        printf("Output write error.\n");
    } else {
        for (i = 0U; i < count; ++i) {
            if (fprintf(output, "%.17g\n", sorted[i]) < 0) {
                printf("Sorted dataset write error.\n");
                break;
            }
        }
    }

    close_output(output);

    printf("Numerical dataset processing completed. Output: %s\n",
           ATD_OUTPUT_FILE);

    free(sorted);
    free(data);
}

void complex_iq_data(void)
{
    double (*data)[2] = NULL;
    size_t count = 0U;
    size_t i;
    long double mean_i = 0.0L;
    long double mean_q = 0.0L;
    long double scale = 0.0L;
    long double sum_squares = 1.0L;
    long double rms;
    FILE *output;

    discard_pending_command_line();

    if (!load_data("COMPLEX I/Q DATA", 2, &data, &count))
        return;

    for (i = 0U; i < count; ++i) {
        long double real = (long double)data[i][0];
        long double imag = (long double)data[i][1];
        long double magnitude = hypotl(real, imag);
        long double n = (long double)(i + 1U);

        if (!isfinite(magnitude)) {
            printf("Magnitude calculation overflow.\n");
            free(data);
            return;
        }

        mean_i = mean_i * ((n - 1.0L) / n) + real / n;
        mean_q = mean_q * ((n - 1.0L) / n) + imag / n;

        if (magnitude != 0.0L) {
            if (scale < magnitude) {
                long double ratio = scale / magnitude;
                sum_squares = 1.0L +
                              sum_squares * ratio * ratio;
                scale = magnitude;
            } else {
                long double ratio = magnitude / scale;
                sum_squares += ratio * ratio;
            }
        }
    }

    rms = (scale == 0.0L)
        ? 0.0L
        : scale * sqrtl(sum_squares / (long double)count);

    if (!isfinite(mean_i) || !isfinite(mean_q) || !isfinite(rms)) {
        printf("Numerical range exceeded.\n");
        free(data);
        return;
    }

    output = open_output("COMPLEX I/Q DATA");

    if (output == NULL) {
        free(data);
        return;
    }

    if (fprintf(output, "I Q Magnitude Phase_Radians\n") < 0) {
        printf("Output write error.\n");
        close_output(output);
        free(data);
        return;
    }

    for (i = 0U; i < count; ++i) {
        long double real = (long double)data[i][0];
        long double imag = (long double)data[i][1];
        long double magnitude = hypotl(real, imag);
        long double phase = atan2l(imag, real);

        if (!isfinite(magnitude) || !isfinite(phase) ||
            fprintf(output, "%.17g %.17g %.17Lg %.17Lg\n",
                    data[i][0], data[i][1],
                    magnitude, phase) < 0) {
            printf("Output calculation/write error.\n");
            close_output(output);
            free(data);
            return;
        }
    }

    if (fprintf(output,
                "\nSamples: %zu\nMean I: %.17Lg\n"
                "Mean Q: %.17Lg\nRMS Magnitude: %.17Lg\n",
                count, mean_i, mean_q, rms) < 0)
        printf("Output write error.\n");

    close_output(output);

    printf("Complex I/Q processing completed. Output: %s\n",
           ATD_OUTPUT_FILE);

    free(data);
}


void co_ordinate_data(void)
{
    double (*data)[2] = NULL;
    size_t count = 0U;
    size_t i;

    double min_x, max_x, min_y, max_y;

    long double mean_x = 0.0L;
    long double mean_y = 0.0L;
    long double path_length = 0.0L;

    FILE *output;

    discard_pending_command_line();

    if (!load_data("CO-ORDINATE DATA", 2, &data, &count))
        return;

    min_x = max_x = data[0][0];
    min_y = max_y = data[0][1];

    for (i = 0U; i < count; ++i) {
        long double x = (long double)data[i][0];
        long double y = (long double)data[i][1];
        long double n = (long double)(i + 1U);

        mean_x = mean_x * ((n - 1.0L) / n) + x / n;
        mean_y = mean_y * ((n - 1.0L) / n) + y / n;

        if (data[i][0] < min_x)
            min_x = data[i][0];

        if (data[i][0] > max_x)
            max_x = data[i][0];

        if (data[i][1] < min_y)
            min_y = data[i][1];

        if (data[i][1] > max_y)
            max_y = data[i][1];

        if (i > 0U) {
            long double dx =
                (long double)data[i][0] - data[i - 1U][0];

            long double dy =
                (long double)data[i][1] - data[i - 1U][1];

            long double distance = hypotl(dx, dy);

            if (!isfinite(distance) ||
                !isfinite(path_length + distance)) {
                printf("Path length exceeded numerical range.\n");
                free(data);
                return;
            }

            path_length += distance;
        }
    }

    if (!isfinite(mean_x) || !isfinite(mean_y)) {
        printf("Coordinate statistics exceeded numerical range.\n");
        free(data);
        return;
    }

    output = open_output("CO-ORDINATE DATA");

    if (output == NULL) {
        free(data);
        return;
    }

    if (fprintf(output, "X Y DistanceFromOrigin AngleRadians\n") < 0) {
        printf("Output write error.\n");
        close_output(output);
        free(data);
        return;
    }

    for (i = 0U; i < count; ++i) {
        long double x = (long double)data[i][0];
        long double y = (long double)data[i][1];

        long double distance = hypotl(x, y);
        long double angle = atan2l(y, x);

        if (!isfinite(distance) || !isfinite(angle) ||
            fprintf(output, "%.17g %.17g %.17Lg %.17Lg\n",
                    data[i][0], data[i][1],
                    distance, angle) < 0) {
            printf("Coordinate output error.\n");
            close_output(output);
            free(data);
            return;
        }
    }

    if (fprintf(output,
                "\nPoints: %zu\n"
                "Centroid X: %.17Lg\n"
                "Centroid Y: %.17Lg\n"
                "Minimum X: %.17g\n"
                "Maximum X: %.17g\n"
                "Minimum Y: %.17g\n"
                "Maximum Y: %.17g\n"
                "Total Path Length: %.17Lg\n",
                count, mean_x, mean_y,
                min_x, max_x, min_y, max_y,
                path_length) < 0)
        printf("Output write error.\n");

    close_output(output);

    printf("Coordinate processing completed. Output: %s\n",
           ATD_OUTPUT_FILE);

    free(data);
}

void process(void){
    char p_com[200];
    int p_run = 1;
    while(p_run == 1){
        printf(" > ");
        if(scanf(" %199s",p_com) != 1){
            p_run = 0;
            break;
        }
        if(strcmp(p_com,"time-series-data") == 0 || strcmp(p_com,"Time-Series-Data") == 0){
            time_series_data();
        }else if(strcmp(p_com,"signal-data") == 0 || strcmp(p_com,"SIGNAL-DATA") == 0){
            signal_data();
        }else if(strcmp(p_com,"co-ordinate-data") == 0 || strcmp(p_com,"CO-ORDINATE-DATA") == 0){
            co_ordinate_data();
        }else if(strcmp(p_com,"complex-i/q-data") == 0 || strcmp(p_com,"COMPLEX-I/Q-DATA") == 0){
            complex_iq_data();
        }else if(strcmp(p_com,"numerical-dataset") == 0 || strcmp(p_com,"NUMERICAL-DATASET") == 0){
            numerical_dataset();
        }else if(strcmp(p_com,"process_exit") == 0 || strcmp(p_com,"PROCESS_EXIT") == 0){
            p_run = 0;
        }else{
            printf("bash:// %s not found\n",p_com);
        }
    }
}
void main_help(void){
    printf("---------------------\n");
    printf("basic commands: \n");
    printf("for help: main_help\n");
    printf("for exit: exit_main\n");
    printf("for shell: shell\n");
    printf("---------------------\n");
    printf("higher level commands: \n");
    printf("for process: process\n");
    printf("in process commands: \n");
    printf("time series data: time-series-data\n");
    printf("signal data: signal-data\n");
    printf("coordinate data: co-ordinate-data\n");
    printf("complex I/Q data: complex-i/q-data\n");
    printf("numerical dataset: numerical-dataset\n");
    printf("---------------------\n");
    printf("message: custom filter support will come next update\n");
    printf("custom filter: custom_filter\n");
    printf("---------------------\n");
    printf("for exit: process_exit\n");
    printf("proccess commands finished\n");
    printf("---------------------\n");
}

int main(void)
{
    int main_run = 1;
    char main_com[200];
    printf("Starting ATD...\n");
    printf("Make sure you will not use space or tab.\n");
    printf("Make sure you will use commands in uppercase or lowercase only.\n");
    while(main_run == 1){
    printf(" > ");
    scanf(" %199s",main_com);    
    if(strcmp(main_com,"shell") == 0 || strcmp(main_com,"SHELL") == 0){
        shell_main();
    }else if(strcmp(main_com,"process") == 0 || strcmp(main_com,"PROCESS") == 0){
        process();
    }else if(strcmp(main_com,"main_help") == 0 || strcmp(main_com,"MAIN_HELP") == 0){
        main_help();
    }else if(strcmp(main_com,"exit_main") == 0 || strcmp(main_com,"EXIT_MAIN") == 0){
        main_run = 0;
    }else{
        printf("bash:// %s not found\n",main_com);
    }
    }
    return 0;
}
