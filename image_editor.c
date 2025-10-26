// Svaicovschi Bogdan-Gabriel 312 CA
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define FILENAME_LEN 200

struct rgb_struct {
	int r;
	int g;
	int b;
};

typedef union union_matrix {
	struct rgb_struct rgb;
	int grayscale;
	int blackandwhite;
} matrice;

typedef struct struct_img {
	unsigned int inaltime;
	unsigned int latime;
	matrice **img;
	int tip;
	unsigned int x1, y1, x2, y2;
} imagine;

int select_command(char *command, imagine *maininfo);

int selected_select(char *arg, imagine *info);

void selected_load(char *arg, imagine *info);
int load(char *file_name, imagine *info);
void txt_read(FILE *file, imagine *info);
void binary_read(FILE *file, imagine *info);
int binread_number(FILE *file);
int binread_gs_wb(FILE *file);
struct rgb_struct binread_rgb(FILE *file);

int selected_save(char *arg, imagine *info);
void txt_write(const char *file_name, imagine *info);
void binwrite_gs_wb(FILE *file, int x);
void binwrite_rgb(FILE *file, struct rgb_struct pixel);
int binary_write(const char *filename, imagine *info);

int selected_crop(imagine *info);

int selected_equalize(imagine *info);

int selected_histogram(char *arg, imagine *info);

int selected_rotate(char *arg, imagine *info);
void square_selection_90right(imagine *info);
void whole_body_90right(imagine *oldinfo);

int selected_apply(char *arg, imagine *info);
int **sharpen(void);
int **blur(void);
int **gaussian_blur(void);
int **edge(void);
int apply_kernel(imagine *info, int **kernel, int divide);

int clamp0_255(int nr);
int max(int *x, int *y);
int min(int *x, int *y);
void swap(matrice *a, matrice *b);
void free_matrice(imagine *wedonotcare);

int clamp0_255(int nr)
{
	int a = 255, b = 0;
	b = max(&nr, &b);
	return min(&a, &b);
}

int max(int *x, int *y)
{
	if (*x > *y)
		return *x;
	return *y;
}

int min(int *x, int *y)
{
	if (*x > *y)
		return *y;
	return *x;
}

int binread_number(FILE *file)
{
	unsigned char el;
	int nr = 0;
	size_t ok = 0;
	ok = fread(&el, sizeof(unsigned char), 1, file);
	while (el >= '0' && el <= '9' && ok) {
		el = el - '0';
		nr = nr * 10;
		nr = nr + (int)el;
		ok = fread(&el, sizeof(unsigned char), 1, file);
	}
	return nr;
}

void binwrite_gs_wb(FILE *file, int x)
{
	unsigned char new_char = (unsigned char)x;
	fwrite(&new_char, sizeof(unsigned char), 1, file);
}

int binread_gs_wb(FILE *file)
{
	unsigned char new_char;
	size_t dummy;
	dummy = fread(&new_char, sizeof(unsigned char), 1, file);
	if (dummy)
		return (int)new_char;
	return -1;
}

void binwrite_rgb(FILE *file, struct rgb_struct pixel)
{
	unsigned char cr = (unsigned char)pixel.r;
	unsigned char cg = (unsigned char)pixel.g;
	unsigned char cb = (unsigned char)pixel.b;

	fwrite(&cr, sizeof(unsigned char), 1, file);
	fwrite(&cg, sizeof(unsigned char), 1, file);
	fwrite(&cb, sizeof(unsigned char), 1, file);
}

struct rgb_struct binread_rgb(FILE *file)
{
	unsigned char cr, cg, cb;
	size_t okr, okg, okb;
	okr = fread(&cr, sizeof(unsigned char), 1, file);
	okg = fread(&cg, sizeof(unsigned char), 1, file);
	okb = fread(&cb, sizeof(unsigned char), 1, file);
	struct rgb_struct el = {-1, -1, -1};
	if (okr)
		el.r = (int)cr;
	if (okg)
		el.g = (int)cg;
	if (okb)
		el.b = (int)cb;
	return el;
}

void binary_read(FILE *file, imagine *info)
{
	unsigned int i, j;

	info->latime = binread_number(file);
	info->inaltime = binread_number(file);
	info->x1 = 0;
	info->y1 = 0;
	info->x2 = info->latime;
	info->y2 = info->inaltime;
	if (info->tip > 1)
		binread_number(file);
	(*info).img = (matrice **)calloc(info->inaltime, sizeof(matrice *));
	for (i = 0; i < info->inaltime; i++) {
		(*info).img[i] = (matrice *)calloc(info->latime, sizeof(matrice));
		for (j = 0; j < info->latime; j++) {
			switch (info->tip) {
			case 3:
				info->img[i][j].rgb = binread_rgb(file);
				break;
			case 2:
				info->img[i][j].grayscale = binread_gs_wb(file);
				break;
			case 1:
				info->img[i][j].blackandwhite = binread_gs_wb(file);
				break;
			}
		}
	}
}

int binary_write(const char *filename, imagine *info)
{
	FILE *file = fopen(filename, "wb");
	unsigned int i, j;
	if (!file) {
		printf("Failed to write %s\n", filename);
		return -1;
	}
	char x = '0';
	char a[50], s[] = "255\n";
	switch (info->tip) {
	case 1:
		x = '4';
		s[0] = '\0';
		break;
	case 2:
		x = '5';
		break;
	case 3:
		x = '6';
		break;
	default:
		fprintf(stderr, "TYPE NOT FOUND");
	}
	sprintf(a, "P%c\n%d %d\n%s", x, info->latime, info->inaltime, s);

	fwrite(a, sizeof(char), strlen(a), file);

	for (i = 0; i < info->inaltime; i++) {
		for (j = 0; j < info->latime; j++) {
			switch (info->tip) {
			case 3:
				binwrite_rgb(file, info->img[i][j].rgb);
				break;
			case 2:
				binwrite_gs_wb(file, info->img[i][j].grayscale);
				break;
			case 1:
				binwrite_gs_wb(file, info->img[i][j].blackandwhite);
				break;
			}
		}
	}
	fclose(file);
	return 0;
}

void txt_read(FILE *file, imagine *info)
{
	unsigned int i, j, dump = 0, ok;
	ok = fscanf(file, "%d%d", &info->latime, &info->inaltime);
	if (ok != 2) {
		printf("Mr Stark... I don't feel so good.\n");
		exit(1);
	}
	info->x1 = 0;
	info->y1 = 0;
	info->x2 = info->latime;
	info->y2 = info->inaltime;

	if (info->tip > 1)
		ok = fscanf(file, "%u", &dump);

	(*info).img = (matrice **)calloc(info->inaltime, sizeof(matrice *));
	for (i = 0; i < info->inaltime; i++) {
		(*info).img[i] = (matrice *)calloc(info->latime, sizeof(matrice));
		for (j = 0; j < info->latime; j++) {
			switch (info->tip) {
			case 3:
				ok = fscanf(file, "%d%d%d", &info->img[i][j].rgb.r,
							&info->img[i][j].rgb.g, &info->img[i][j].rgb.b);
				break;
			case 2:
				ok = fscanf(file, "%d", &info->img[i][j].grayscale);
				break;
			case 1:
				ok = fscanf(file, "%d", &info->img[i][j].blackandwhite);
				break;
			}
			if (ok != 3 && ok != 1)
				printf(" Eroare citire txt\n");
		}
	}
}

void txt_write(const char *file_name, imagine *info)
{
	FILE *file = fopen(file_name, "wt");
	char x = '0';
	unsigned int i, j;
	char s[] = "255\n";
	switch (info->tip) {
	case 1:
		x = '1';
		s[0] = '\0';
		break;
	case 2:
		x = '2';
		break;
	case 3:
		x = '3';
		break;
	default:
		fprintf(stderr, "TYPE NOT FOUND");
	}
	fprintf(file, "P%c\n%d %d\n%s", x, info->latime, info->inaltime, s);

	for (i = 0; i < info->inaltime; i++) {
		for (j = 0; j < info->latime; j++) {
			switch (info->tip) {
			case 3:
				fprintf(file, "%d %d %d ", info->img[i][j].rgb.r,
						info->img[i][j].rgb.g, info->img[i][j].rgb.b);
				break;
			case 2:
				fprintf(file, "%d ", info->img[i][j].grayscale);
				break;
			case 1:
				fprintf(file, "%d ", info->img[i][j].blackandwhite);
				break;
			}
		}
		fprintf(file, "\n");
	}
	fclose(file);
}

int load(char *file_name, imagine *info)
{
	int dummy;
	unsigned char char_control;
	FILE *file = fopen(file_name, "rb");
	if (!file) {
		printf("Failed to load %s\n", file_name);
		return -1;
	}

	dummy = fread(&char_control, sizeof(unsigned char), 1, file);
	if (char_control == 'P') {
		dummy = fread(&char_control, sizeof(unsigned char), 1, file);
		if (char_control >= '4' && char_control <= '6') {
			info->tip = (int)(char_control - '3');
			dummy = fread(&char_control, sizeof(unsigned char), 1, file);
			if (dummy != 1)
				fprintf(stderr, "something's wrong here\n");
			binary_read(file, info);
		} else if (char_control > '0' && char_control < '4') {
			info->tip = (int)(char_control - '0');
			dummy = fread(&char_control, sizeof(unsigned char), 1, file);
			if (dummy != 1)
				fprintf(stderr, "something's wrong here\n");

			fpos_t pos;
			fgetpos(file, &pos);
			fclose(file);
			file = fopen(file_name, "rt");
			fsetpos(file, &pos);
			txt_read(file, info);
		}
	}

	fclose(file);
	printf("Loaded %s\n", file_name);
	return 0;
}

void selected_load(char *arg, imagine *info)
{
	char file_name[100];
	int ok;
	if (info->tip > 0)
		free_matrice(info);
	int dummy = sscanf(arg, "%s", file_name);
	if (dummy != 1)
		fprintf(stdin, "Invalid command\n");
	ok = load(file_name, info);
	if (ok == -1)
		info->tip = -1;
}

void free_matrice(imagine *wedonotcare)
{
	unsigned int i;
	for (i = 0; i < wedonotcare->inaltime; i++)
		free(wedonotcare->img[i]);
	free(wedonotcare->img);
}

int selected_select(char *arg, imagine *info)
{
	unsigned int ok = 1, i = 0;
	int colturi[4];
	char c = '\0';
	if (info->tip < 1) {
		printf("No image loaded\n");
		return -1;
	}

	if (strstr(arg, "ALL")) {
		info->x1 = 0;
		info->y1 = 0;
		info->x2 = info->latime;
		info->y2 = info->inaltime;
		printf("Selected ALL\n");
		return 1;
	}

	i = 0;
	while (c != '\n') {
		c = arg[i];
		i++;
		if (c != ' ' && c != '\n' && c != '-' && (c < '0' || c > '9')) {
			printf("Invalid command\n");
			return -1;
		}
	}

	int nr =
		sscanf(arg, "%d%d%d%d", colturi, colturi + 1, colturi + 2, colturi + 3);
	if (nr != 4) {
		printf("Invalid command\n");
		return -1;
	}
	for (i = 0; i < 4; i++)
		ok = ok &
			(colturi[i] >= 0 &&
			 ((i % 2 == 0 && colturi[i] <= (int)info->latime) ||
			  (i % 2 == 1 && colturi[i] <= (int)info->inaltime)));

	ok &= (colturi[0] != colturi[2]);
	ok &= (colturi[1] != colturi[3]);
	if (ok == 1) {
		info->x1 = min(colturi, colturi + 2);
		info->x2 = max(colturi, colturi + 2);
		info->y1 = min(colturi + 1, colturi + 3);
		info->y2 = max(colturi + 1, colturi + 3);
		printf("Selected %d %d %d %d\n", info->x1, info->y1, info->x2,
			   info->y2);
	} else {
		printf("Invalid set of coordinates\n");
	}

	return 0;
}

int selected_save(char *arg, imagine *info)
{
	if (info->tip < 1) {
		printf("No image loaded\n");
		return -1;
	}
	char *token;
	token = strtok(arg, "\n ");
	char *file_name;
	file_name = token;
	token = strtok(NULL, "\n ");
	if (token && strcmp(token, "ascii") == 0)
		txt_write(file_name, info);
	else
		binary_write(file_name, info);

	printf("Saved %s\n", file_name);
	return 1;
}

int selected_crop(imagine *info)
{
	int i, j;
	int nou_latime, nou_inaltime;
	if (info->tip < 1) {
		printf("No image loaded\n");
		return -1;
	}
	nou_latime = info->x2 - info->x1;
	nou_inaltime = info->y2 - info->y1;

	matrice **cropped_img;
	cropped_img = (matrice **)calloc(nou_inaltime, sizeof(matrice *));

	for (i = 0; i < nou_inaltime; i++) {
		cropped_img[i] = (matrice *)calloc(nou_latime, sizeof(matrice));
		for (j = 0; j < nou_latime; j++)
			cropped_img[i][j] = info->img[i + info->y1][j + info->x1];
	}
	free_matrice(info);
	info->img = cropped_img;
	info->latime = nou_latime;
	info->inaltime = nou_inaltime;
	info->x1 = 0;
	info->x2 = info->latime;
	info->y1 = 0;
	info->y2 = info->inaltime;
	printf("Image cropped\n");
	return 0;
}

int selected_equalize(imagine *info)
{
	unsigned int i = 0, j = 0;
	if (info->tip < 1) {
		printf("No image loaded\n");
		return -1;
	} else if (info->tip != 2) {
		printf("Black and white image needed\n");
		return -1;
	}
	long H[256] = {0};
	for (i = 0; i < info->inaltime; i++)
		for (j = 0; j < info->latime; j++)
			H[info->img[i][j].grayscale]++;

	long sum_h[256] = {0};
	sum_h[0] = H[0];

	for (i = 1; i < 256; i++)
		sum_h[i] = sum_h[i - 1] + H[i];
	double val = 0;
	double area = (double)(info->latime) * (info->inaltime);
	for (i = 0; i < info->inaltime; i++)
		for (j = 0; j < info->latime; j++) {
			val = ((double)sum_h[info->img[i][j].grayscale] * 255 / area);
			val = round(val);
			info->img[i][j].grayscale = clamp0_255((int)val);
		}
	printf("Equalize done\n");
	return 0;
}

int selected_histogram(char *arg, imagine *info)
{
	unsigned int i, j;
	unsigned int y = 0, x = 0;
	char *argument = strtok(arg, "\n ");
	if (argument) {
		x = atoi(argument);
		argument = strtok(NULL, "\n ");
	}
	if (argument) {
		y = atoi(argument);
		argument = strtok(NULL, "\n ");
	}
	if (info->tip < 1) {
		printf("No image loaded\n");
		return -1;
	}
	if (argument || x == 0 || y == 0 || y % 2 != 0) {
		printf("Invalid command\n");
		return -1;
	}

	if (info->tip != 2) {
		printf("Black and white image needed\n");
		return -1;
	}

	unsigned long interval = 256 / y;
	long h[256] = {0};
	for (i = 0; i < info->inaltime; i++)
		for (j = 0; j < info->latime; j++)
			h[info->img[i][j].grayscale]++;

	long *histograma = (long *)calloc(y, sizeof(long));
	long maxim = 0;
	for (i = 0; i < 256; i++) {
		histograma[i / interval] += h[i];
		if (histograma[i / interval] > maxim)
			maxim = histograma[i / interval];
	}
	for (i = 0; i < y; i++) {
		unsigned int nr_asterix = (histograma[i] * x) / maxim;
		printf("%d\t|\t", nr_asterix);
		for (j = 0; j < nr_asterix; j++)
			printf("*");
		printf("\n");
	}
	free(histograma);
	return 0;
}

int selected_apply(char *arg, imagine *info)
{
	char *token = strtok(arg, "\n ");
	int **kernel;
	int divide = 1;
	int ok = 0;
	if (info->tip < 1) {
		printf("No image loaded\n");
		return -1;
	}
	if (!token) {
		printf("Invalid command\n");
		return -1;
	}

	if (info->tip == 2) {
		printf("Easy, Charlie Chaplin\n");
		return -1;
	}

	if (strcmp(token, "SHARPEN") == 0) {
		kernel = sharpen();
		ok = 1;
		printf("APPLY SHARPEN done\n");
	} else if (strcmp(token, "BLUR") == 0) {
		kernel = blur();
		divide = 9;
		ok = 1;
		printf("APPLY BLUR done\n");
	} else if (strcmp(token, "GAUSSIAN_BLUR") == 0) {
		kernel = gaussian_blur();
		divide = 16;
		ok = 1;
		printf("APPLY GAUSSIAN_BLUR done\n");
	} else if (strcmp(token, "EDGE") == 0) {
		kernel = edge();
		ok = 1;
		printf("APPLY EDGE done\n");
	}
	if (ok == 0) {
		printf("APPLY parameter invalid\n");
		return -1;
	}
	return apply_kernel(info, kernel, divide);
}

int apply_kernel(imagine *info, int **kernel, int divide)
{
	struct rgb_struct **aplicatia;
	int indici[3] = {-1, 0, 1};
	int i, j, k, y;
	int aux_x1 = info->x1, aux_x2 = info->x2, aux_y1 = info->y1,
		aux_y2 = info->y2;
	if (info->x1 == 0)
		aux_x1 = 1;
	if (info->x2 == info->latime)
		aux_x2 = info->x2 - 1;
	if (info->y1 == 0)
		aux_y1 = 1;
	if (info->y2 == info->inaltime)
		aux_y2 = info->y2 - 1;

	int apl_latime = aux_x2 - aux_x1;
	int apl_inaltime = aux_y2 - aux_y1;
	struct rgb_struct suma;
	aplicatia =
		(struct rgb_struct **)calloc(apl_inaltime, sizeof(struct rgb_struct *));

	for (i = 0; i < apl_inaltime; i++) {
		aplicatia[i] =
			(struct rgb_struct *)calloc(apl_latime, sizeof(struct rgb_struct));
		for (j = 0; j < apl_latime; j++) {
			suma.r = 0;
			suma.g = 0;
			suma.b = 0;
			for (k = 0; k < 3; k++)
				for (y = 0; y < 3; y++) {
					suma.r += info->img[i + indici[k] + aux_y1]
									   [j + indici[y] + aux_x1]
										   .rgb.r *
						kernel[1 + indici[k]][1 + indici[y]];
					suma.g += info->img[i + indici[k] + aux_y1]
									   [j + indici[y] + aux_x1]
										   .rgb.g *
						kernel[1 + indici[k]][1 + indici[y]];
					suma.b += info->img[i + indici[k] + aux_y1]
									   [j + indici[y] + aux_x1]
										   .rgb.b *
						kernel[1 + indici[k]][1 + indici[y]];
				}

			suma.r /= divide;
			suma.g /= divide;
			suma.b /= divide;
			suma.r = clamp0_255(suma.r);
			suma.g = clamp0_255(suma.g);
			suma.b = clamp0_255(suma.b);
			aplicatia[i][j] = suma;
		}
	}

	for (i = 0; i < apl_inaltime; i++) {
		for (j = 0; j < apl_latime; j++)
			info->img[aux_y1 + i][aux_x1 + j].rgb = aplicatia[i][j];
		free(aplicatia[i]);
	}
	free(aplicatia);
	for (i = 0; i < 3; i++)
		free(kernel[i]);
	free(kernel);
	return 0;
}

int selected_rotate(char *arg, imagine *info)
{
	int rotation;
	int is_entire_img = 0, is_square = 0;
	int dummy = sscanf(arg, "%d", &rotation);
	if (info->tip < 1) {
		printf("No image loaded\n");
		return -1;
	}
	if (info->x1 == 0 && info->y1 == 0 && info->latime == info->x2 &&
		info->inaltime == info->y2) {
		is_entire_img = 1;
	}
	if (info->x2 - info->x1 == info->y2 - info->y1)
		is_square = 1;

	if (is_square != 1 && is_entire_img != 1) {
		printf("The selection must be a square\n");
		return -1;
	}

	if (rotation % 90 != 0 || rotation < -360 || rotation > 360) {
		printf("Unsupported rotation angle\n");
		return -1;
	}
	if (dummy == 0) {
		printf("Invalid command\n");
		return -1;
	}

	printf("Rotated %d\n", rotation);

	if (rotation < 0)
		rotation = 360 + rotation;
	if (rotation == 0 || rotation == 360)
		return 0;
	int rotations_to_right = rotation / 90;
	if (is_square == 1)
		for (int i = 0; i < rotations_to_right; i++)
			square_selection_90right(info);
	else if (is_entire_img == 1)
		for (int i = 0; i < rotations_to_right; i++)
			whole_body_90right(info);

	return 0;
}

int **sharpen(void)
{
	int **kernel, i;
	kernel = (int **)malloc(3 * sizeof(int *));
	for (i = 0; i < 3; i++)
		kernel[i] = (int *)malloc(3 * sizeof(int));
	kernel[0][0] = 0;
	kernel[2][0] = 0;
	kernel[0][2] = 0;
	kernel[2][2] = 0;
	kernel[0][1] = -1;
	kernel[1][0] = -1;
	kernel[2][1] = -1;
	kernel[1][2] = -1;
	kernel[1][1] = 5;
	return kernel;
}

int **blur(void)
{
	int **kernel, i;
	kernel = (int **)malloc(3 * sizeof(int *));
	for (i = 0; i < 3; i++)
		kernel[i] = (int *)malloc(3 * sizeof(int));
	kernel[0][0] = 1;
	kernel[2][0] = 1;
	kernel[0][2] = 1;
	kernel[0][1] = 1;
	kernel[1][0] = 1;
	kernel[2][1] = 1;
	kernel[1][2] = 1;
	kernel[1][1] = 1;
	kernel[2][2] = 1;
	return kernel;
}

int **gaussian_blur(void)
{
	int **kernel, i;
	kernel = (int **)malloc(3 * sizeof(int *));
	for (i = 0; i < 3; i++)
		kernel[i] = (int *)malloc(3 * sizeof(int));
	kernel[0][0] = 1;
	kernel[2][0] = 1;
	kernel[0][2] = 1;
	kernel[2][2] = 1;
	kernel[0][1] = 2;
	kernel[1][0] = 2;
	kernel[2][1] = 2;
	kernel[1][2] = 2;
	kernel[1][1] = 4;
	return kernel;
}

int **edge(void)
{
	int **kernel, i;
	kernel = (int **)malloc(3 * sizeof(int *));
	for (i = 0; i < 3; i++)
		kernel[i] = (int *)malloc(3 * sizeof(int));
	kernel[0][0] = -1;
	kernel[2][0] = -1;
	kernel[0][2] = -1;
	kernel[2][2] = -1;
	kernel[0][1] = -1;
	kernel[1][0] = -1;
	kernel[2][1] = -1;
	kernel[1][2] = -1;
	kernel[1][1] = 8;
	return kernel;
}

int select_command(char *command, imagine *maininfo)
{
	char first_word[10];
	int dummy = sscanf(command, "%s%*c", first_word);
	if (dummy == 0)
		return 2;  // just newline
	if (strcmp(first_word, "LOAD") == 0) {
		selected_load(command + 5, maininfo);
	} else if (strcmp(first_word, "SELECT") == 0) {
		selected_select(command + 7, maininfo);
	} else if (strcmp(first_word, "SAVE") == 0) {
		selected_save(command + 5, maininfo);
	} else if (strcmp(first_word, "CROP") == 0) {
		selected_crop(maininfo);
	} else if (strcmp(first_word, "HISTOGRAM") == 0) {
		selected_histogram(command + 10, maininfo);
	} else if (strcmp(first_word, "ROTATE") == 0) {
		selected_rotate(command + 7, maininfo);
	} else if (strcmp(first_word, "EQUALIZE") == 0) {
		selected_equalize(maininfo);
	} else if (strcmp(first_word, "APPLY") == 0) {
		selected_apply(command + 6, maininfo);
	} else if (strcmp(first_word, "EXIT") == 0) {
		if (maininfo->tip > 0)
			free_matrice(maininfo);
		else
			printf("No image loaded\n");
		return 0;
	} else {
		return -1;
	}

	return 1;
}

void swap(matrice *a, matrice *b)
{
	matrice x = *a;
	*a = *b;
	*b = x;
}

void square_selection_90right(imagine *info)
{
	int i = 0, j = 0;
	int lat = info->x2 - info->x1;
	for (i = 0; i < lat; i++)
		for (j = 0; j < i; j++)
			swap(&info->img[info->y1 + i][info->x1 + j],
				 &info->img[info->y1 + j][info->x1 + i]);

	for (i = 0; i < lat; i++) {
		for (j = 0; j < lat / 2; j++)
			swap(&info->img[info->y1 + i][info->x1 + j],
				 &info->img[info->y1 + i][info->x1 + lat - j - 1]);
	}
}

void whole_body_90right(imagine *oldinfo)
{
	imagine newinfo;
	unsigned int i = 0, j = 0;
	newinfo.latime = oldinfo->inaltime;
	newinfo.x2 = oldinfo->inaltime;
	newinfo.inaltime = oldinfo->latime;
	newinfo.y2 = oldinfo->latime;
	newinfo.x1 = 0;
	newinfo.y1 = 0;
	newinfo.tip = oldinfo->tip;
	newinfo.img = (matrice **)calloc(newinfo.inaltime, sizeof(matrice *));
	for (i = 0; i < newinfo.inaltime; i++) {
		newinfo.img[i] = (matrice *)calloc(newinfo.latime, sizeof(matrice));
		for (j = 0; j < newinfo.latime; j++)
			newinfo.img[i][j] = oldinfo->img[j][i];
	}

	for (i = 0; i < newinfo.inaltime; i++)
		for (j = 0; j < newinfo.latime / 2; j++)
			swap(&newinfo.img[i][j], &newinfo.img[i][newinfo.latime - j - 1]);

	for (i = 0; i < oldinfo->inaltime; i++)
		free(oldinfo->img[i]);
	free(oldinfo->img);

	*oldinfo = newinfo;
}

int main(void)
{
	imagine maininfo;
	maininfo.tip = 0;
	int result;
	char *dummy;
	char command[FILENAME_LEN] = {'\0'};
	while (1) {
		result = 2;
		dummy = fgets(command, FILENAME_LEN, stdin);
		if (dummy)
			result = select_command(command, &maininfo);
		if (result == -1)
			printf("Invalid command\n");
		if (result == 0)
			break;
	}
	return 0;
}
