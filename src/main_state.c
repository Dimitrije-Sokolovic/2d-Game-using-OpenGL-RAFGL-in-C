
#include <main_state.h>
#include <glad/glad.h>
#include <math.h>


#include <rafgl.h>

#include <game_constants.h>

static rafgl_raster_t doge;
static rafgl_raster_t upscaled_doge;
static rafgl_raster_t raster, raster2;
static rafgl_raster_t checker;

static rafgl_texture_t texture;

static rafgl_spritesheet_t hero;
static rafgl_spritesheet_t hero2;
static rafgl_spritesheet_t bat;
static rafgl_spritesheet_t coin;

rafgl_pixel_rgb_t sample, resulting, pix;

typedef struct _particle_t
{
    float x, y, dx, dy;
    int life;


} particle_t;

#define MAX_PARTICLES 500
particle_t particles[MAX_PARTICLES];
particle_t rain_particles[MAX_PARTICLES];
particle_t blood_particles[MAX_PARTICLES];

int particle_timer = 10;
int particle_active = 0;
int bleed_active = 0;
int bleed_particle_timer = 10;
int particle_spawn_x;
int particle_spawn_y;


//17 razlicitih tajlova i 17 rastera koji ce da predstavljaju te tajlove i koje cemo da ucitamo
#define NUMBER_OF_TILES 17
rafgl_raster_t tiles[NUMBER_OF_TILES];
#define NUMBER_OF_COIN_TILES 10
rafgl_raster_t coins[NUMBER_OF_COIN_TILES];

//velicina matrice, koliki da nam bude svet i ta matrica
#define WORLD_SIZE 128
int tile_world[WORLD_SIZE][WORLD_SIZE];
int coin_pos[WORLD_SIZE][WORLD_SIZE];
int bat_pos[WORLD_SIZE][WORLD_SIZE];

int hover_coins = 5;

#define TILE_SIZE 64

static int raster_width = RASTER_WIDTH, raster_height = RASTER_HEIGHT;


//------------------------ rainbow bats -------------------------------
float bat_start_x = 400;  // starting horizontal position
float bat_start_y = 400;  // starting vertical position
float bat_speed = 1.0;       // speed of movement
float amplitude_x = 200;  // amplitude of horizontal motion (width of rainbow arc)
float amplitude_y = 100;  // amplitude of vertical motion (height of rainbow arc)
float frequency = 0.1f;   // frequency of oscillation
float bat_angle = 0.0f;       // phase angle for sine wave
// ------------------------------------------------------------------------

//------------------------------------------wiggle -------------------------------

float target_x = 200 + 10;
float target_y = 200;
float current_x = -200;
float current_y = 200;
float slide_speed = 5.0f;
int is_wiggling = 0;
int wiggle_frames = 0;
float wiggle_intensity = 1.0f;

int current_x2 = 850;
int coin_drop = 0;



//za skrinsotovanje
static char save_file[256];
int save_file_no = 0;
int i, y, x;

//kamera x i kamera y je postavljeno na 600,600 na pocetku
int camx = 600, camy = 600;
int hero_pos_x = RASTER_WIDTH / 2 - TILE_SIZE / 2;
int hero_pos_y = RASTER_HEIGHT / 2 - TILE_SIZE / 2;


//--------------------------------------- pop animacija ----------------------------------------------
int pop_active = 0;
float pop_timer = 0.0f;
float pop_duration = 0.10f;
float pop_radius = 0.0f;
float pop_max_radius = TILE_SIZE * 1.5f;
int pop_tile_x, pop_tile_y;
// ------------------------------------- pop animacija ------------------------------------------------
// ------------------------------------- bat_dead animacija -------------------------------------------
int bat_dead = 0;
// -------------------------------------bat_dead animacija --------------------------------------------


// ------------------------------------- char dobija udarac ---------------------------------------------
int coin_bat_hit = 0;
int bat_hit = 0;
int coin_hit = 0;
int char_got_hit_timer = 100;
int hit_hover = 8;
int hit_brojac = 1;
// ------------------------------------- char dobija udarac ---------------------------------------------
int gold_hover = 30;
int hover_frames = 0;

int coins_collected = 6;
int total_health = 4;

int guide_x = 200;
int dugme_x = 200;
int guide_y = 0;
int smer = 0;

float fbrojac = 0;

int add_gold_flag = 0;
uint32_t add_gold_color = 0x0000FFFF;
add_gold_font_size = 10;
char add_gold_string[10];
char try_again[10];
char exit_string[10];

int lose_health_flag = 0;
char lose_health_string[10];

// ---------- skor tabla promenljive -----------------
int rect_x = 0;
int rect_y = 0;
int rect_width = 50;
int rect_height = 50;
int fill_color = rafgl_RGB(255, 0, 0);
//pix.rgba = rafgl_RGB(255, 0, 0);
// ---------- skor tabla promenljive -----------------





void draw_particles(rafgl_raster_t *raster)
{
    int i;
    particle_t p;
    for(i = 0; i < MAX_PARTICLES; i++)
    {
        p = particles[i];
        if(p.life <= 0) continue;
        //funkcijom draw line iscrtavamo liniju (uradjeno preko bresenhamnov alg. za iscrtavanje duzi)
        //
        //kako radi: na nekom rasteru od tacke x0, y0, do x1, y1, isrtaj duz u boji toj i toj
        //x0 i y0 se racunaju tako sto od trenutne pozicije oduzmemo brzinu kojom se krecemo, dakle to nam je otprilike prethodna pozicija
        rafgl_raster_draw_line(raster, p.x - p.dx, p.y - p.dy, p.x, p.y, rafgl_RGB(255, 255,  0));
    }
}

void draw_blood_particles(rafgl_raster_t *raster)
{
    int i;
    particle_t p;
    for(i = 0; i < MAX_PARTICLES; i++)
    {
        p = blood_particles[i];
        if(p.life <= 0) continue;
        //funkcijom draw line iscrtavamo liniju (uradjeno preko bresenhamnov alg. za iscrtavanje duzi)
        //
        //kako radi: na nekom rasteru od tacke x0, y0, do x1, y1, isrtaj duz u boji toj i toj
        //x0 i y0 se racunaju tako sto od trenutne pozicije oduzmemo brzinu kojom se krecemo, dakle to nam je otprilike prethodna pozicija
        rafgl_raster_draw_line(raster, p.x - p.dx, p.y - p.dy, p.x, p.y, rafgl_RGB(255, 0,  0));
    }
}

void draw_rain_particles(rafgl_raster_t *raster)
{
    int i;
    particle_t p;
    for(i = 0; i < MAX_PARTICLES; i++)
    {
        p = rain_particles[i];
        if(p.life <= 0) continue;
        //funkcijom draw line iscrtavamo liniju (uradjeno preko bresenhamnov alg. za iscrtavanje duzi)
        //
        //kako radi: na nekom rasteru od tacke x0, y0, do x1, y1, isrtaj duz u boji toj i toj
        //x0 i y0 se racunaju tako sto od trenutne pozicije oduzmemo brzinu kojom se krecemo, dakle to nam je otprilike prethodna pozicija
        rafgl_raster_draw_line(raster, p.x - p.dx, p.y - p.dy, p.x, p.y, rafgl_RGB(10,225, 245));
    }
}

static float elasticity = 0.6;


void draw_sprite(rafgl_raster_t *raster, rafgl_spritesheet_t *spritesheet, int sheet_x, int sheet_y, int x, int y, int k)
{
    int fl, fr, fu, fd;
    int flc, frc, fuc, fdc;
    int xi, yi;

    rafgl_pixel_rgb_t sampled;

    fl = x;
    fr = x + spritesheet->frame_width;
    fu = y;
    fd = y + spritesheet->frame_height;

    flc = rafgl_max_m(fl, 0);
    frc = rafgl_min_m(fr, raster->width);
    fuc = rafgl_max_m(fu, 0);
    fdc = rafgl_min_m(fd, raster->height);

    for(yi = fuc; yi < fdc; yi++)
    {
        for(xi = flc; xi < frc; xi++)
        {
            sampled = pixel_at_m(spritesheet->sheet, sheet_x * spritesheet->frame_width + xi - fl, sheet_y * spritesheet->frame_height + yi - fu);
            if(sampled.rgba != RAFGL_COLOUR_KEY.rgba)
            {
                if(k == 1){
                    sampled.r = 255;
                    sampled.g = 0;
                    sampled.b = 0;
                }else if(k == 2){
                    sampled.r = 255;
                    sampled.g = 234;
                    sampled.b = 0;
                }

                pixel_at_pm(raster, xi, yi) = sampled;
            }
        }
    }

}

void draw_sprite_standing(rafgl_raster_t *raster, rafgl_spritesheet_t *spritesheet, int sheet_x, int sheet_y, int x, int y, int counter)
{
    int fl, fr, fu, fd;
    int flc, frc, fuc, fdc;
    int xi, yi;

    rafgl_pixel_rgb_t sampled;

    fl = x;
    fr = x + spritesheet->frame_width;
    fu = y;
    fd = y + spritesheet->frame_height;

    flc = rafgl_max_m(fl, 0);
    frc = rafgl_min_m(fr, raster->width);
    fuc = rafgl_max_m(fu, 0);
    fdc = rafgl_min_m(fd, raster->height);



    for(yi = fuc; yi < fdc; yi++)
    {
        for(xi = flc; xi < frc; xi++)
        {
            sampled = pixel_at_m(spritesheet->sheet, sheet_x * spritesheet->frame_width + xi - fl, sheet_y * spritesheet->frame_height + yi - fu);
            if(sampled.rgba != RAFGL_COLOUR_KEY.rgba)
            {
                if(counter%8 == 0){
                    sampled.r = 255;
                    sampled.g = 0;
                    sampled.b = 0;
                }
                pixel_at_pm(raster, xi, yi) = sampled;
            }
        }
    }


}

void update_particles(float delta_time)
{
    int i;
    for(i = 0; i < MAX_PARTICLES; i++)
    {
        if(particles[i].life <= 0) continue;


        particles[i].life--;


        particles[i].x += particles[i].dx;
        particles[i].y += particles[i].dy;
        particles[i].dx *= 0.995f;
        particles[i].dy *= 0.995f;
        particles[i].dy += 0.05;


    }
}

void update_rain_particles(float delta_time)
{
    int i;
    for(i = 0; i < MAX_PARTICLES; i++)
    {
        if(rain_particles[i].life <= 0) continue;


        rain_particles[i].life--;


        rain_particles[i].x +=rain_particles[i].dx;
        rain_particles[i].y += rain_particles[i].dy;
        rain_particles[i].dx *= 0.995f;
        rain_particles[i].dy *= 0.995f;
        rain_particles[i].dy += 0.05;


    }
}

void update_blood_particles(float delta_time)
{
    int i;
    for(i = 0; i < MAX_PARTICLES; i++)
    {
        if(blood_particles[i].life <= 0) continue;


        blood_particles[i].life--;


        blood_particles[i].x +=blood_particles[i].dx;
        blood_particles[i].y += blood_particles[i].dy;
        blood_particles[i].dx *= 0.995f;
        blood_particles[i].dy *= 0.995f;
        blood_particles[i].dy += 0.05;


    }
}






//poziva se samo jednom
void init_tilemap(void)
{
    int x, y;

    //prolazimo kroz svet i randomujemo
    //i imamo 20% ssanse za generisanje drveca i 80%sanse da generisemo travu
    //
    for(y = 0; y < WORLD_SIZE; y++)
    {
        for(x = 0; x < WORLD_SIZE; x++)
        {
            if(randf() <0.2f)
            {
                //generisanje drveca, tajlovi sa indeksima 3,4,5
                tile_world[y][x] = 3 + rand() % 3;
                coin_pos[y][x] = 0;
                bat_pos[y][x] = 0;
            }
            else
            {
                // oznaci da postoji coin
                if(randf()< 0.05f){
                    tile_world[y][x] = rand() % 3;
                    coin_pos[y][x] = 1;
                    bat_pos[y][x] = 0;
                }else{
                    // oznaci da je ovde slepi mis verovatnoca 2.5%
                    if(randf()< 0.05f){
                        tile_world[y][x] = rand() % 3;
                        coin_pos[y][x] = 0;
                        //printf("napravljen mis\n");
                        bat_pos[y][x] = 1;
                    }else{
                        tile_world[y][x] = rand() % 3;
                        coin_pos[y][x] = 0;
                        bat_pos[y][x] = 0;
                    }
                }

            }
        }
    }
}

//renderujemo tilemap tako sto ga ucrtavamo u neki raster
//zelimo da iscrtamo tajlove koje samo trenutno mozemo da vidimo a ne sve
//tako da cemo izracunati x0 i y0 kao indeks skroz gornjeg levog tajla
//i x1 i y1 kao indeks skroz donjeg desnog tajla
//zavise nam od pozicije kamere
int coin_hover = 15;
int coin_hover_endgame = 15;
int coin_animation_frame = 0;
int coin_animation_frame_endgame = 0;
int bat_hover = 30;
int bat_animation_frame = 0;
int bat_hover_endgame = 30;
int bat_animation_frame_endgame = 0;
void render_tilemap(rafgl_raster_t *raster)
{
    int x, y;
    int x0 = camx / TILE_SIZE;
    //koliko nam tajlova staje na ekran tajlovano po x koordinati
    //tj ako nam je ekran sirok 640 piksela, u njega staje 10 tajlova, a ovo +1 dodajemo
    //u slucaju kada se nalazimo na nekoj ivici, pa nam se prikazuje po pola tajla
    //i za y imamo +2, jer ima onih drveca koji imaju viska gore
    //pa da ne bismo to odsekli
    int x1 = x0 + (raster_width / TILE_SIZE) + 1;
    int y0 = camy / TILE_SIZE;
    int y1 = y0 + (raster_height / TILE_SIZE) + 2;

    //klempujemo
    if(x0 < 0) x0 = 0;
    if(y0 < 0) y0 = 0;
    if(x1 < 0) x1 = 0;
    if(y1 < 0) y1 = 0;

    //klempujemo
    if(x0 >= WORLD_SIZE) x0 = WORLD_SIZE - 1;
    if(y0 >= WORLD_SIZE) y0 = WORLD_SIZE - 1;
    if(x1 >= WORLD_SIZE) x1 = WORLD_SIZE - 1;
    if(y1 >= WORLD_SIZE) y1 = WORLD_SIZE - 1;

    //pointer ka tipu tajla kojeg trenutno iscrtavamo
    //inace tajlovi su nam ucitani dole u for petlji u inicijalizaciji
    rafgl_raster_t *draw_tile;

    //prolazimo sa y i x od y0 do y1 i od x0 do x1, to su svi tajlovi koji se vide
    //tj svi tajlovi koje treba da iscrtamo
    //kako izvlacimo koji je to tip tajla, tako sto uzimamo tile_world sa tom pozicijom i to modujemo sa brojem tajlova
    //i zatim to dodoao na niz tiles, tj pokazivac na pocetak niza
    // ovo je kao da smo uradili &tiles[tile_world[y][x] % NUMBER_OF_TILES)]
    //zatim pozivamo funkciju za iscrtavanje rastera i njoj prosledjujemo na koji raster, kog tipa je tajl i
    //na kojoj poziciji
    //x*tile_size(tj to je pozicija tog tajla u svetu), ali mi ga zelimo u odnosu na pocetak ekrana, tako da zato oduzimamo i camx
    //
    //u vecini slucajeva ce nam ovo (- draw_tile->height + TILE_SIZE) biti 0, tj to nece raditi nista
    // ali u slucaju da je taj tajl malo veci po y, njega cemo samo pomeriti malo gore
    //
    //nama je bitan redosled iscrtavanja tajlova, tako da moramo prvo da iscrtamo sve gornje, pa tek onda sve donje tajlove
    //jer donji moze da sadrzi ono sto se crta preko onog iznad
    //da radimo suprotno, ne bismo videli vrhove jelki, jer bi one bile ispod tajlova koji su se preslikali preko njih
    //
    //a ukoliko kod y ne bismo stavili ovaj offset, tajl bi krenuo da se iscrtava odakle bi trebao inace, tako da bismo imali vrhove i providan deo
    //dok bi donji deo jelkica bio presecen, jer se nista ne bi iscrtavalo nakon sto se iscrta prvih 64piksela po y
    //
    for(y = y0; y <= y1; y++)
    {
        for(x = x0; x <= x1; x++)
        {
            draw_tile = tiles + (tile_world[y][x] % NUMBER_OF_TILES);
            rafgl_raster_draw_raster(raster, draw_tile, x * TILE_SIZE - camx, y * TILE_SIZE - camy - draw_tile->height + TILE_SIZE);

            if(coin_pos[y][x] == 1){
                if(coin_hover == 0)
                {
                    coin_animation_frame = (coin_animation_frame + 1) % 10;
                    coin_hover = 15;
                }
                else
                {
                    //coin_animation_frame = (coin_animation_frame + 1) % 10;
                    coin_hover--;
                }
                draw_tile = coins + coin_animation_frame;
                rafgl_raster_draw_raster(raster, draw_tile, x * TILE_SIZE - camx, y * TILE_SIZE - camy);
                //printf("Coin Animation Frame: %d\n", coin_animation_frame);
            }


            if(bat_pos[y][x] == 1){
                if(bat_hover == 0)
                {
                    bat_animation_frame = (bat_animation_frame + 1) % 4;
                    bat_hover = 30;
                }
                else
                {
                    //coin_animation_frame = (coin_animation_frame + 1) % 10;
                    bat_hover--;
                }
                //draw_tile = coins + coin_animation_frame;
                rafgl_raster_draw_spritesheet(raster, &bat, bat_animation_frame, 0, x * TILE_SIZE - camx, y * TILE_SIZE - camy);
                //printf("napravio misa\n");
                //printf("Coin Animation Frame: %d\n", coin_animation_frame);
            }

            // Pop efekat crtanje linija
            if (pop_active && x == pop_tile_x && y == pop_tile_y)
            {
                float angle;
                float line_length;
                float line_x, line_y;

                for (int i = 0; i < 14; i++)
                {
                    angle = i * (3.14 / 7.0);
                    line_length = pop_radius * 0.5f;

                    line_x = x * TILE_SIZE - camx + TILE_SIZE / 2 + line_length * cos(angle);
                    line_y = y * TILE_SIZE - camy + TILE_SIZE / 2 + line_length * sin(angle);

                    rafgl_raster_draw_line(raster, x * TILE_SIZE - camx + TILE_SIZE / 2, y * TILE_SIZE - camy + TILE_SIZE / 2, line_x, line_y, rafgl_RGB(255, 255, 0));
                }
            }

            if (bat_dead && x == pop_tile_x && y == pop_tile_y)
            {
                float angle;
                float line_length;
                float line_x, line_y;

                for (int i = 0; i < 14; i++)
                {
                    angle = i * (3.14 / 7.0f);
                    line_length = pop_radius * 0.5f;

                    line_x = x * TILE_SIZE - camx + TILE_SIZE / 2 - line_length * cos(angle);
                    line_y = y * TILE_SIZE - camy + TILE_SIZE / 2 - line_length * sin(angle);

                    rafgl_raster_draw_line(raster, x * TILE_SIZE - camx + TILE_SIZE / 2, y * TILE_SIZE - camy + TILE_SIZE / 2, line_x, line_y, rafgl_RGB(255, 0, 0));
                }
            }

        }
    }



    //vrv je ovo selektor
    //rafgl_raster_draw_rectangle(raster, selected_x * TILE_SIZE - camx, selected_y * TILE_SIZE - camy, TILE_SIZE, TILE_SIZE, rafgl_RGB(255, 255, 0));



}


void main_state_init(GLFWwindow *window, void *args, int width, int height)
{
    /* inicijalizacija */
    /* raster init nam nije potreban ako radimo load from image */
    rafgl_raster_load_from_image(&doge, "res/images/doge.png");
    rafgl_raster_load_from_image(&checker, "res/images/checker32.png");

    raster_width = width;
    raster_height = height;

    rafgl_raster_init(&upscaled_doge, raster_width, raster_height);
    rafgl_raster_bilinear_upsample(&upscaled_doge, &doge);


    rafgl_raster_init(&raster, raster_width, raster_height);
    rafgl_raster_init(&raster2, raster_width, raster_height);
    rafgl_spritesheet_init(&hero, "res/images/character.png", 10, 4);

    rafgl_spritesheet_init(&hero2, "res/images/sprite N.png", 4, 4);
    rafgl_spritesheet_init(&bat, "res/images/bat N.png", 4, 4);


    hero_pos_x = raster_width / 2 - TILE_SIZE / 2;
    hero_pos_y = raster_height / 2 - TILE_SIZE / 2;

    //inicijalizacija pozicije kamere
    camx = (WORLD_SIZE * TILE_SIZE - raster_width) / 2;
    camy = (WORLD_SIZE * TILE_SIZE - raster_height) / 2;

    int i;

    //naziv putanje do tajla kog zelimo da ucitamo
    char tile_path[256];

    //prolazimo kroz sve tajlove i ucitavamo slike u rastere za odgovarajuce pozicije u nizu
    for(i = 0; i < NUMBER_OF_TILES; i++)
    {
        //ovde ce see samo zameniti ovo %d sa trenutnim indeksom u foru
        //tako da cemo u tiles niz imati ucitane sve slike redosledom od 0 do16
        sprintf(tile_path, "res/tiles/svgset%dN.png", i);
        rafgl_raster_load_from_image(&tiles[i], tile_path);
    }
    // ucitavanje coin rastera
    for(i = 0; i < NUMBER_OF_COIN_TILES; i++)
    {
        sprintf(tile_path, "res/moji_tilovi/G-%d.png", i+1);
        rafgl_raster_load_from_image(&coins[i], tile_path);
    }

    //i sada kada imamo ucitane tajloce mozemo i da inicijalizujemo tilemapu
    init_tilemap();
    rafgl_texture_init(&texture);
}


int pressed;
float location = 0;
float selector = 0;
int boja= 0;
int boja1 = 0;
int endgame_brojac = 1;

//brzina kretanja karaktera
int hero_speed = 150;
//flag da li se krecemo ili stojimo
int animation_running = 0;
//koji je indeks slike po x osi iz spritesheeta, tj koju kolonu gledamo
int animation_frame = 0;
//koji je indeks slike po y osi iz spritesheeta, tj koji red gledamo
int direction = 0;
//int hover_frames = 0;
int tint_count = 255;

int broj_batova = 50;
float bat_positions_x[50];
float bat_positions_y[50];
float bat_directions_x[50];
float bat_directions_y[50];

char end_coins_string[30];
char end_health_string[30];
char rezime[30];

int bat1x = 400, bat1y = 400, bat2x, bat2y, bat3x, bat3y;

//da se ne menja u svakom frameu, da ne bismo prebrzo isli kroz animaciju
//vec kazemo koliko frameova da traje neka animacija, tj jedna slicica


void main_state_update(GLFWwindow *window, float delta_time, rafgl_game_data_t *game_data, void *args)
{
    // ako smo ispunili uslov za kraj igre onda se igra pauzira i menja se ekran
    if(coins_collected == 10 || total_health == 0){
        if(tint_count > 0){
            for(int y = 0; y < raster_height; y++)
            {

                for(int x = 0; x < raster_width; x++)
                {

                    sample = pixel_at_m(raster, x, y);
                    if((sample.r == 0) && (sample.b == 0) && (sample.g == 0)){
                        continue;
                    }else{
                        if(sample.r >0) sample.r = sample.r - 1;
                        if(sample.g >0) sample.g = sample.g - 1;
                        if(sample.b >0) sample.b = sample.b - 1;
                    }

                    resulting.rgba = rafgl_RGB(sample.r, sample.g, sample.b);

                    pixel_at_m(raster, x, y) = resulting;
                }
            }
            tint_count--;
        }else{

            float xn, yn;
            int cx = game_data->mouse_pos_x, cy= game_data->mouse_pos_y;
            int cr = 10;
            float dist;
            rafgl_pixel_rgb_t circle, background;
            circle.rgba = rafgl_RGB(255, 255, 255);
            background.rgba = rafgl_RGB(0, 0, 0);

            //endgame_brojac = endgame_brojac%800;
            coin_drop = coin_drop%800;
            if(coins_collected == 10){

                for(y = 0; y<raster.height; y++){
                    for(x = 0; x<raster.width; x++){
                        // ignorisi dugme
                        if(x>=dugme_x-1 && x<=dugme_x+200 && y>= 600-1 && y<= 600+50) continue;
                        pixel_at_m(raster, x, y).rgba = rafgl_RGB(0,0,0);

                    }
                }

                // fade efekat kad je mis preko dugmeta
                if(game_data->mouse_pos_x >= dugme_x && game_data->mouse_pos_x<= dugme_x+200 && game_data->mouse_pos_y>= 600 && game_data->mouse_pos_y<= 600+50){
                    rafgl_raster_draw_rectangle(&raster, dugme_x-1, 600-1, 200+1, 50+1, rafgl_RGB(0, 255, 0));
                    for(y = 600; y<600+50; y++){
                        for(x = dugme_x; x<dugme_x+200; x++){
                            if(boja<255){
                                pixel_at_m(raster, x, y).r = boja;
                                pixel_at_m(raster, x, y).g = boja;
                                pixel_at_m(raster, x, y).b = boja;
                            }else{
                                pixel_at_m(raster, x, y).r = 255;
                                pixel_at_m(raster, x, y).g = 255;
                                pixel_at_m(raster, x, y).b = 255;
                            }
                        }
                    }
                    boja+=2;
                    if(boja >= 255) boja = 255;

                    circle.rgba = rafgl_RGB(0, 255, 0);
                }else{
                    rafgl_raster_draw_rectangle(&raster, dugme_x-1, 600-1, 200+1, 50+1, rafgl_RGB(255, 255, 255));
                    for(y = 600; y<600+50; y++){
                        for(x = dugme_x; x<dugme_x+200; x++){
                            if(boja>0){
                                pixel_at_m(raster, x, y).r = boja;
                                pixel_at_m(raster, x, y).g = boja;
                                pixel_at_m(raster, x, y).b = boja;
                            }else{
                                pixel_at_m(raster, x, y).r = 0;
                                pixel_at_m(raster, x, y).g = 0;
                                pixel_at_m(raster, x, y).b = 0;

                            }
                        }
                    }
                    boja-=2;
                    if(boja <= 0) boja = 0;


                }
                // ------------------- drugo dugme ---------------------------------
                if(game_data->mouse_pos_x >= dugme_x +300 && game_data->mouse_pos_x<= dugme_x+200 +300 && game_data->mouse_pos_y>= 600 && game_data->mouse_pos_y<= 600+50){
                    rafgl_raster_draw_rectangle(&raster, dugme_x-1 + 300, 600-1, 200+1, 50+1, rafgl_RGB(255, 0, 0));
                    for(y = 600; y<600+50; y++){
                        for(x = dugme_x +300; x<dugme_x+200 +300; x++){
                            if(boja1<255){
                                pixel_at_m(raster, x, y).r = boja1;
                                pixel_at_m(raster, x, y).g = boja1;
                                pixel_at_m(raster, x, y).b = boja1;
                            }else{
                                pixel_at_m(raster, x, y).r = 255;
                                pixel_at_m(raster, x, y).g = 255;
                                pixel_at_m(raster, x, y).b = 255;
                            }
                        }
                    }
                    boja1+=2;
                    if(boja1 >= 255) boja1 = 255;

                    circle.rgba = rafgl_RGB(255, 0, 0);
                }else{
                    rafgl_raster_draw_rectangle(&raster, dugme_x-1 +300, 600-1, 200+1, 50+1, rafgl_RGB(255, 255, 255));
                    for(y = 600; y<600+50; y++){
                        for(x = dugme_x + 300; x<dugme_x+200 +300; x++){
                            if(boja1>0){
                                pixel_at_m(raster, x, y).r = boja1;
                                pixel_at_m(raster, x, y).g = boja1;
                                pixel_at_m(raster, x, y).b = boja1;
                            }else{
                                pixel_at_m(raster, x, y).r = 0;
                                pixel_at_m(raster, x, y).g = 0;
                                pixel_at_m(raster, x, y).b = 0;

                            }
                        }
                    }
                    boja1-=2;
                    if(boja1 <= 0) boja1 = 0;


                }
                if(coin_hover_endgame == 0)
                {
                    coin_animation_frame_endgame = (coin_animation_frame_endgame + 1) % 10;
                    coin_hover_endgame = 15;
                }
                else
                {
                    //coin_animation_frame = (coin_animation_frame + 1) % 10;
                    coin_hover_endgame--;
                }
                if(bat_hover_endgame == 0)
                {
                    bat_animation_frame_endgame = (bat_animation_frame_endgame + 1) % 4;
                    bat_hover_endgame = 30;
                }
                else
                {
                    //coin_animation_frame = (coin_animation_frame + 1) % 10;
                    bat_hover_endgame--;
                }
                //rafgl_raster_draw_raster(raster, rafgl_RGB(0,0,0),guide_x+60, 50);
                rafgl_raster_t *draw_tile;
                draw_tile = coins + coin_animation_frame_endgame;
                //rafgl_raster_draw_raster(&raster, draw_tile, 545, 285);



                snprintf(rezime, sizeof(rezime), "Stats:");
                snprintf(end_health_string, sizeof(end_health_string), "- Health lost: %d", 3-total_health);
                snprintf(end_coins_string, sizeof(end_coins_string), "- Coins collected: %dx", coins_collected);
                snprintf(try_again, sizeof(try_again), "Try again");
                snprintf(exit_string, sizeof(exit_string), "Exit game");

                if (current_x < target_x) {
                    current_x += slide_speed;
                    if (current_x > target_x) {
                        current_x = target_x;
                    }
                }
                if (current_x2 > target_x) {
                    current_x2 -= slide_speed;
                    if (current_x2 < target_x) {
                        current_x2 = target_x;
                    }
                }


                if (current_x == target_x && !is_wiggling) {
                    is_wiggling = 1;
                }
                if (current_x2 == target_x && !is_wiggling) {
                    is_wiggling = 1;
                }


                if (is_wiggling) {
                    if (wiggle_frames < 100) {

                        float wiggle_offset_x = (rand() % 5 - 2) * wiggle_intensity;
                        rafgl_raster_draw_string(&raster, "Success!", current_x2 + 100 + wiggle_offset_x, 50, rafgl_RGB(0, 255, 0), 14);
                        rafgl_raster_draw_string(&raster, "Stats:", current_x + wiggle_offset_x, 200, rafgl_RGB(255, 255, 0), 10);
                        rafgl_raster_draw_string(&raster, end_health_string, current_x2+20+wiggle_offset_x, 250, rafgl_RGB(255, 255, 0), 10);
                        rafgl_raster_draw_string(&raster, end_coins_string, current_x+20+wiggle_offset_x, 300, rafgl_RGB(255, 255, 0), 10);
                        rafgl_raster_draw_string(&raster, "You have beat the game!", current_x + wiggle_offset_x+30, 150, rafgl_RGB(0, 255, 0), 10);
                        rafgl_raster_draw_raster(&raster, draw_tile, current_x2+wiggle_offset_x+360, 285);
                        wiggle_frames++;
                    } else {
                        rafgl_raster_draw_string(&raster, "Success!", current_x2 + 100, 50, rafgl_RGB(0, 255, 0), 14);
                        rafgl_raster_draw_string(&raster, "You have beat the game!", current_x+30, 150, rafgl_RGB(0, 255, 0), 10);
                        rafgl_raster_draw_string(&raster, end_health_string, current_x2+20, 250, rafgl_RGB(255, 255, 0), 10);
                        rafgl_raster_draw_string(&raster, end_coins_string, current_x+20, 300, rafgl_RGB(255, 255, 0), 10);
                        rafgl_raster_draw_string(&raster, "Stats:", current_x, 200, rafgl_RGB(255, 255, 0), 10);
                        rafgl_raster_draw_raster(&raster, draw_tile, current_x2+360, 285);
                    }
                } else {
                    rafgl_raster_draw_string(&raster, "Success!", current_x2 + 100, 50, rafgl_RGB(0, 255, 0), 14);
                    rafgl_raster_draw_string(&raster, "You have beat the game!", current_x+30, 150, rafgl_RGB(0, 255, 0), 10);
                    rafgl_raster_draw_string(&raster, end_health_string, current_x2+20, 250, rafgl_RGB(255, 255, 0), 10);
                    rafgl_raster_draw_string(&raster, end_coins_string, current_x+20, 300, rafgl_RGB(255, 255, 0), 10);
                    rafgl_raster_draw_string(&raster, "Stats:", current_x, 200, rafgl_RGB(255, 255, 0), 10);
                    rafgl_raster_draw_raster(&raster, draw_tile, current_x2+360, 285);
                }

                rafgl_raster_draw_string(&raster, try_again, dugme_x+27, 602, rafgl_RGB(0, 128, 0), 10);
                rafgl_raster_draw_string(&raster, exit_string, dugme_x+27+300, 602, rafgl_RGB(128, 0, 0), 10);

                rafgl_raster_draw_raster(&raster, draw_tile, 50, (coin_drop+=2)*2.36);
                rafgl_raster_draw_raster(&raster, draw_tile, 100, coin_drop*2.13);
                rafgl_raster_draw_raster(&raster, draw_tile, 150, coin_drop*2.65);
                rafgl_raster_draw_raster(&raster, draw_tile, 200, coin_drop*2.23);
                rafgl_raster_draw_raster(&raster, draw_tile, 250, coin_drop*2.86);
                rafgl_raster_draw_raster(&raster, draw_tile, 300, coin_drop*3.05);
                rafgl_raster_draw_raster(&raster, draw_tile, 350, coin_drop*2.92);
                rafgl_raster_draw_raster(&raster, draw_tile, 400, coin_drop*2.45);
                rafgl_raster_draw_raster(&raster, draw_tile, 450, coin_drop*1.65);
                rafgl_raster_draw_raster(&raster, draw_tile, 500, coin_drop*2.06);
                rafgl_raster_draw_raster(&raster, draw_tile, 550, coin_drop*2.64);
                rafgl_raster_draw_raster(&raster, draw_tile, 600, coin_drop*2.13);
                rafgl_raster_draw_raster(&raster, draw_tile, 650, coin_drop*2.78);
                rafgl_raster_draw_raster(&raster, draw_tile, 700, coin_drop*2.32);
                rafgl_raster_draw_raster(&raster, draw_tile, 750, coin_drop*1.78);
                rafgl_raster_draw_raster(&raster, draw_tile, 775, coin_drop*2.69);
                rafgl_raster_draw_raster(&raster, draw_tile, 625, coin_drop*2.87);
                rafgl_raster_draw_raster(&raster, draw_tile, 525, coin_drop*2.41);
                rafgl_raster_draw_raster(&raster, draw_tile, 325, coin_drop*2.99);
                rafgl_raster_draw_raster(&raster, draw_tile, 225, coin_drop*2.84);

                rafgl_raster_draw_raster(&raster, draw_tile, 50, -100 + coin_drop*2.67);
                rafgl_raster_draw_raster(&raster, draw_tile, 100, -100 +coin_drop*2.13);
                rafgl_raster_draw_raster(&raster, draw_tile, 150, -100 +coin_drop*2.65);
                rafgl_raster_draw_raster(&raster, draw_tile, 200, -100 +coin_drop*2.23);
                rafgl_raster_draw_raster(&raster, draw_tile, 250, -100 +coin_drop*2.86);
                rafgl_raster_draw_raster(&raster, draw_tile, 300, -100 +coin_drop*3.05);
                rafgl_raster_draw_raster(&raster, draw_tile, 350, -100 +coin_drop*2.92);
                rafgl_raster_draw_raster(&raster, draw_tile, 400, -100 +coin_drop*2.45);
                rafgl_raster_draw_raster(&raster, draw_tile, 450, -100 +coin_drop*1.65);
                rafgl_raster_draw_raster(&raster, draw_tile, 500, -100 +coin_drop*2.06);
                rafgl_raster_draw_raster(&raster, draw_tile, 550, -100 +coin_drop*2.64);
                rafgl_raster_draw_raster(&raster, draw_tile, 600, -100 +coin_drop*2.13);
                rafgl_raster_draw_raster(&raster, draw_tile, 650, -100 +coin_drop*2.78);
                rafgl_raster_draw_raster(&raster, draw_tile, 700, -100 +coin_drop*2.32);
                rafgl_raster_draw_raster(&raster, draw_tile, 750, -100 +coin_drop*1.78);
                rafgl_raster_draw_raster(&raster, draw_tile, 775, -100 +coin_drop*2.69);
                rafgl_raster_draw_raster(&raster, draw_tile, 625, -100 +coin_drop*2.87);
                rafgl_raster_draw_raster(&raster, draw_tile, 525, -100 +coin_drop*2.41);
                rafgl_raster_draw_raster(&raster, draw_tile, 325, -100 +coin_drop*2.99);
                rafgl_raster_draw_raster(&raster, draw_tile, 225, -100 +coin_drop*2.84);

                rafgl_raster_draw_raster(&raster, draw_tile, 50, -250 + coin_drop*2.67);
                rafgl_raster_draw_raster(&raster, draw_tile, 100, -250 + coin_drop*2.13);
                rafgl_raster_draw_raster(&raster, draw_tile, 150, -250 + coin_drop*2.65);
                rafgl_raster_draw_raster(&raster, draw_tile, 200, -250 + coin_drop*2.23);
                rafgl_raster_draw_raster(&raster, draw_tile, 250, -250 + coin_drop*2.86);
                rafgl_raster_draw_raster(&raster, draw_tile, 300, -250 + coin_drop*3.05);
                rafgl_raster_draw_raster(&raster, draw_tile, 350, -250 + coin_drop*2.92);
                rafgl_raster_draw_raster(&raster, draw_tile, 400, -250 + coin_drop*2.45);
                rafgl_raster_draw_raster(&raster, draw_tile, 450, -250 + coin_drop*1.65);
                rafgl_raster_draw_raster(&raster, draw_tile, 500, -250 + coin_drop*2.06);
                rafgl_raster_draw_raster(&raster, draw_tile, 550, -250 + coin_drop*2.64);
                rafgl_raster_draw_raster(&raster, draw_tile, 600, -250 + coin_drop*2.13);
                rafgl_raster_draw_raster(&raster, draw_tile, 650, -250 + coin_drop*2.78);
                rafgl_raster_draw_raster(&raster, draw_tile, 700, -250 + coin_drop*2.32);
                rafgl_raster_draw_raster(&raster, draw_tile, 750, -250 + coin_drop*1.78);
                rafgl_raster_draw_raster(&raster, draw_tile, 775, -250 + coin_drop*2.69);
                rafgl_raster_draw_raster(&raster, draw_tile, 625, -250 + coin_drop*2.87);
                rafgl_raster_draw_raster(&raster, draw_tile, 525, -250 + coin_drop*2.41);
                rafgl_raster_draw_raster(&raster, draw_tile, 325, -250 + coin_drop*2.99);
                rafgl_raster_draw_raster(&raster, draw_tile, 225, -250 + coin_drop*2.84);
/*
                rafgl_raster_draw_string(&raster, "Success!", guide_x+60, 50, rafgl_RGB(0, 255, 0), 14);
                rafgl_raster_draw_string(&raster, "You have beat the game!", guide_x+20, 150, rafgl_RGB(255, 255, 0), 10);
                rafgl_raster_draw_string(&raster, rezime, guide_x+10, 200, rafgl_RGB(255, 255, 0), 10);
                rafgl_raster_draw_string(&raster, end_health_string, guide_x+20, 250, rafgl_RGB(255, 255, 0), 10);
                rafgl_raster_draw_string(&raster, end_coins_string, guide_x+20, 300, rafgl_RGB(255, 255, 0), 10);*/
            }else if(total_health == 0){
                for(y = 0; y<raster.height; y++){
                    for(x = 0; x<raster.width; x++){
                        if(x>=dugme_x-1 && x<=dugme_x+200 && y>= 600-1 && y<= 600+50) continue;
                        pixel_at_m(raster, x, y).rgba = rafgl_RGB(0,0,0);
                    }
                }



                // fade efekat kad je mis preko dugmeta
                if(game_data->mouse_pos_x >= dugme_x && game_data->mouse_pos_x<= dugme_x+200 && game_data->mouse_pos_y>= 600 && game_data->mouse_pos_y<= 600+50){
                    rafgl_raster_draw_rectangle(&raster, dugme_x-1, 600-1, 200+1, 50+1, rafgl_RGB(0, 255, 0));
                    for(y = 600; y<600+50; y++){
                        for(x = dugme_x; x<dugme_x+200; x++){
                            if(boja<255){
                                pixel_at_m(raster, x, y).r = boja;
                                pixel_at_m(raster, x, y).g = boja;
                                pixel_at_m(raster, x, y).b = boja;
                            }else{
                                pixel_at_m(raster, x, y).r = 255;
                                pixel_at_m(raster, x, y).g = 255;
                                pixel_at_m(raster, x, y).b = 255;
                            }
                        }
                    }
                    boja+=2;
                    if(boja >= 255) boja = 255;

                    circle.rgba = rafgl_RGB(0, 255, 0);
                }else{
                    rafgl_raster_draw_rectangle(&raster, dugme_x-1, 600-1, 200+1, 50+1, rafgl_RGB(255, 255, 255));
                    for(y = 600; y<600+50; y++){
                        for(x = dugme_x; x<dugme_x+200; x++){
                            if(boja>0){
                                pixel_at_m(raster, x, y).r = boja;
                                pixel_at_m(raster, x, y).g = boja;
                                pixel_at_m(raster, x, y).b = boja;
                            }else{
                                pixel_at_m(raster, x, y).r = 0;
                                pixel_at_m(raster, x, y).g = 0;
                                pixel_at_m(raster, x, y).b = 0;

                            }
                        }
                    }
                    boja-=2;
                    if(boja <= 0) boja = 0;


                }
                // ------------------- drugo dugme ---------------------------------
                if(game_data->mouse_pos_x >= dugme_x +300 && game_data->mouse_pos_x<= dugme_x+200 +300 && game_data->mouse_pos_y>= 600 && game_data->mouse_pos_y<= 600+50){
                    rafgl_raster_draw_rectangle(&raster, dugme_x-1 + 300, 600-1, 200+1, 50+1, rafgl_RGB(255, 0, 0));
                    for(y = 600; y<600+50; y++){
                        for(x = dugme_x +300; x<dugme_x+200 +300; x++){
                            if(boja1<255){
                                pixel_at_m(raster, x, y).r = boja1;
                                pixel_at_m(raster, x, y).g = boja1;
                                pixel_at_m(raster, x, y).b = boja1;
                            }else{
                                pixel_at_m(raster, x, y).r = 255;
                                pixel_at_m(raster, x, y).g = 255;
                                pixel_at_m(raster, x, y).b = 255;
                            }
                        }
                    }
                    boja1+=2;
                    if(boja1 >= 255) boja1 = 255;

                    circle.rgba = rafgl_RGB(255, 0, 0);
                }else{
                    rafgl_raster_draw_rectangle(&raster, dugme_x-1 +300, 600-1, 200+1, 50+1, rafgl_RGB(255, 255, 255));
                    for(y = 600; y<600+50; y++){
                        for(x = dugme_x + 300; x<dugme_x+200 +300; x++){
                            if(boja1>0){
                                pixel_at_m(raster, x, y).r = boja1;
                                pixel_at_m(raster, x, y).g = boja1;
                                pixel_at_m(raster, x, y).b = boja1;
                            }else{
                                pixel_at_m(raster, x, y).r = 0;
                                pixel_at_m(raster, x, y).g = 0;
                                pixel_at_m(raster, x, y).b = 0;

                            }
                        }
                    }
                    boja1-=2;
                    if(boja1 <= 0) boja1 = 0;


                }


                if(coin_hover_endgame == 0)
                {
                    coin_animation_frame_endgame = (coin_animation_frame_endgame + 1) % 10;
                    coin_hover_endgame = 15;
                }
                else
                {
                    //coin_animation_frame = (coin_animation_frame + 1) % 10;
                    coin_hover_endgame--;
                }
                if(bat_hover_endgame == 0)
                {
                    bat_animation_frame_endgame = (bat_animation_frame_endgame + 1) % 4;
                    bat_hover_endgame = 30;
                }
                else
                {
                    //coin_animation_frame = (coin_animation_frame + 1) % 10;
                    bat_hover_endgame--;
                }
                //rafgl_raster_draw_raster(raster, rafgl_RGB(0,0,0),guide_x+60, 50);
                rafgl_raster_t *draw_tile;
                draw_tile = coins + coin_animation_frame_endgame;
                //rafgl_raster_draw_raster(&raster, draw_tile, 545, 285);



                /*for (int i = 0; i < broj_batova; i++)
                {
                    bat_positions_x[i] = 400;
                    bat_positions_y[i] = 400;
                    float angle = (rand() % 360) * (3.14 / 180.0);
                    bat_directions_x[i] = cos(angle);
                    printf("%f", bat_directions_x[i]);
                    bat_directions_y[i] = sin(angle);
                }*/

                /*rafgl_raster_draw_spritesheet(&raster, &bat, bat_animation_frame_endgame, 0, 800-(endgame_brojac++), 150);
                rafgl_raster_draw_spritesheet(&raster, &bat, bat_animation_frame_endgame, 0, 800-(endgame_brojac), 400);
                rafgl_raster_draw_spritesheet(&raster, &bat, bat_animation_frame_endgame, 0, 800-(endgame_brojac), 550
                */
                /*for(int i = 0; i<50 ; i++){
                    bat_positions_x[i] = bat_positions_x[i] + bat_directions_x[i]*2;
                    bat_positions_y[i] = bat_positions_y[i] + bat_directions_y[i]*2;

                }*/
/*
                rafgl_raster_draw_spritesheet(&raster, &bat, bat_animation_frame_endgame, 0, bat_positions_x[i], bat_positions_y[i]);
                rafgl_raster_draw_spritesheet(&raster, &bat, bat_animation_frame_endgame, 0, bat_positions_x[i], bat_positions_y[i]);
                rafgl_raster_draw_spritesheet(&raster, &bat, bat_animation_frame_endgame, 0, bat_positions_x[i], bat_positions_y[i]);*/

                //draw_sprite(&raster, &bat, bat_animation_frame_endgame, 0, 800-(endgame_brojac++), 150);
                //rafgl_raster_draw_spritesheet(&raster, &bat, bat_animation_frame_endgame, 0, 800-(endgame_brojac++), 150);



                if(endgame_brojac<800 && smer%2==0){
                    printf("usao1...\n");
                    rafgl_raster_draw_spritesheet(&raster, &bat, bat_animation_frame_endgame, 0, 800-(endgame_brojac++), 150);
                    rafgl_raster_draw_spritesheet(&raster, &bat, bat_animation_frame_endgame, 0, 800-(endgame_brojac), 400);
                    rafgl_raster_draw_spritesheet(&raster, &bat, bat_animation_frame_endgame, 0, 800-(endgame_brojac), 550);
                    rafgl_raster_draw_spritesheet(&raster, &bat, bat_animation_frame_endgame, 0, 800-(endgame_brojac), 800-endgame_brojac);
                    rafgl_raster_draw_spritesheet(&raster, &bat, bat_animation_frame_endgame, 0, 800-(endgame_brojac), 0+endgame_brojac);
                }else if(endgame_brojac<800 && smer%2==1){
                    printf("usao2...\n");
                    rafgl_raster_draw_spritesheet(&raster, &bat, bat_animation_frame_endgame, 0, 0+(endgame_brojac++), 150);
                    rafgl_raster_draw_spritesheet(&raster, &bat, bat_animation_frame_endgame, 0, 0+(endgame_brojac), 400);
                    rafgl_raster_draw_spritesheet(&raster, &bat, bat_animation_frame_endgame, 0, 0+(endgame_brojac), 550);
                    rafgl_raster_draw_spritesheet(&raster, &bat, bat_animation_frame_endgame, 0, 0+(endgame_brojac), 0+endgame_brojac);
                    rafgl_raster_draw_spritesheet(&raster, &bat, bat_animation_frame_endgame, 0, 0+(endgame_brojac), 800-endgame_brojac);
                }else{
                    endgame_brojac = 0;
                    smer++;
                }




                bat_angle += bat_speed;


                float new_x = bat_start_x + amplitude_x * sin(frequency * bat_angle);
                float new_y = bat_start_y + amplitude_y * cos(frequency * bat_angle);

                rafgl_raster_draw_spritesheet(&raster, &bat, bat_animation_frame_endgame, 0, new_x, new_y);
                rafgl_raster_draw_spritesheet(&raster, &bat, bat_animation_frame_endgame, 0, new_x -50, new_y -50);
                rafgl_raster_draw_spritesheet(&raster, &bat, bat_animation_frame_endgame, 0, new_x + 50, new_y + 50);
                rafgl_raster_draw_spritesheet(&raster, &bat, bat_animation_frame_endgame, 0, new_x +50, new_y - 50);
                rafgl_raster_draw_spritesheet(&raster, &bat, bat_animation_frame_endgame, 0, new_x - 50, new_y + 50);

/*
                rafgl_raster_draw_spritesheet(&raster, &bat, bat_animation_frame_endgame, 0, 800-(endgame_brojac), 400);
                rafgl_raster_draw_spritesheet(&raster, &bat, bat_animation_frame_endgame, 0, 800-(endgame_brojac), 550);
                rafgl_raster_draw_spritesheet(&raster, &bat, bat_animation_frame_endgame, 0, 800-(endgame_brojac), 800-endgame_brojac);
                rafgl_raster_draw_spritesheet(&raster, &bat, bat_animation_frame_endgame, 0, 800-(endgame_brojac), 150+endgame_brojac);
                rafgl_raster_draw_spritesheet(&raster, &bat, bat_animation_frame_endgame, 0, 800-(endgame_brojac), 150);
                rafgl_raster_draw_spritesheet(&raster, &bat, bat_animation_frame_endgame, 0, 0+endgame_brojac, 150);
                rafgl_raster_draw_spritesheet(&raster, &bat, bat_animation_frame_endgame, 0, 0+endgame_brojac, 300);
                rafgl_raster_draw_spritesheet(&raster, &bat, bat_animation_frame_endgame, 0, 0+endgame_brojac, 600);
                rafgl_raster_draw_spritesheet(&raster, &bat, bat_animation_frame_endgame, 0, 0+endgame_brojac, 150+endgame_brojac);
                rafgl_raster_draw_spritesheet(&raster, &bat, bat_animation_frame_endgame, 0, 0+endgame_brojac, 250+endgame_brojac);
                rafgl_raster_draw_spritesheet(&raster, &bat, bat_animation_frame_endgame, 0, 0+endgame_brojac, 350+endgame_brojac);
                rafgl_raster_draw_spritesheet(&raster, &bat, bat_animation_frame_endgame, 0, 0+2*endgame_brojac, 450);
                rafgl_raster_draw_spritesheet(&raster, &bat, bat_animation_frame_endgame, 0, 0+2*endgame_brojac, 600);
                rafgl_raster_draw_spritesheet(&raster, &bat, bat_animation_frame_endgame, 0, 0+2*endgame_brojac, 700);

                rafgl_raster_draw_spritesheet(&raster, &bat, bat_animation_frame_endgame, 0, 400+2*endgame_brojac, 400-endgame_brojac);
                rafgl_raster_draw_spritesheet(&raster, &bat, bat_animation_frame_endgame, 0, 400+2*endgame_brojac, 400+endgame_brojac);
                rafgl_raster_draw_spritesheet(&raster, &bat, bat_animation_frame_endgame, 0, 400-2*endgame_brojac, 400-endgame_brojac);
                rafgl_raster_draw_spritesheet(&raster, &bat, bat_animation_frame_endgame, 0, 400-2*endgame_brojac, 400+endgame_brojac);

                rafgl_raster_draw_spritesheet(&raster, &bat, bat_animation_frame_endgame, 0, 400+endgame_brojac, 400-2*endgame_brojac);
                rafgl_raster_draw_spritesheet(&raster, &bat, bat_animation_frame_endgame, 0, 400+endgame_brojac, 400+2*endgame_brojac);
                rafgl_raster_draw_spritesheet(&raster, &bat, bat_animation_frame_endgame, 0, 400-endgame_brojac, 400-2*endgame_brojac);
                rafgl_raster_draw_spritesheet(&raster, &bat, bat_animation_frame_endgame, 0, 400-endgame_brojac, 400+2*endgame_brojac);

                rafgl_raster_draw_spritesheet(&raster, &bat, bat_animation_frame_endgame, 0, 400+2*endgame_brojac, 400-2*endgame_brojac);
                rafgl_raster_draw_spritesheet(&raster, &bat, bat_animation_frame_endgame, 0, 400+2*endgame_brojac, 400+2*endgame_brojac);
                rafgl_raster_draw_spritesheet(&raster, &bat, bat_animation_frame_endgame, 0, 400-2*endgame_brojac, 400-2*endgame_brojac);
                rafgl_raster_draw_spritesheet(&raster, &bat, bat_animation_frame_endgame, 0, 400-2*endgame_brojac, 400+2*endgame_brojac);
*/
                snprintf(rezime, sizeof(rezime), "Stats:");
                snprintf(end_health_string, sizeof(end_health_string), "- Health lost: %d", total_health);
                snprintf(end_coins_string, sizeof(end_coins_string), "- Coins collected: %dx", coins_collected);
                snprintf(try_again, sizeof(try_again), "Try again");
                snprintf(exit_string, sizeof(exit_string), "Exit game");

                if (current_x < target_x) {
                    current_x += slide_speed;
                    if (current_x > target_x) {
                        current_x = target_x;
                    }
                }
                if (current_x2 > target_x) {
                    current_x2 -= slide_speed;
                    if (current_x2 < target_x) {
                        current_x2 = target_x;
                    }
                }


                if (current_x == target_x && !is_wiggling) {
                    is_wiggling = 1;
                }
                if (current_x2 == target_x && !is_wiggling) {
                    is_wiggling = 1;
                }


                if (is_wiggling) {
                    if (wiggle_frames < 100) {

                        float wiggle_offset_x = (rand() % 5 - 2) * wiggle_intensity;
                        rafgl_raster_draw_string(&raster, "Defeat!", current_x2 + wiggle_offset_x + 100, 50, rafgl_RGB(255, 0, 0), 14);
                        rafgl_raster_draw_string(&raster, "Stats:", current_x + wiggle_offset_x, 200, rafgl_RGB(255, 255, 0), 10);
                        rafgl_raster_draw_string(&raster, end_health_string, current_x2+20+wiggle_offset_x, 250, rafgl_RGB(255, 255, 0), 10);
                        rafgl_raster_draw_string(&raster, end_coins_string, current_x+20+wiggle_offset_x, 300, rafgl_RGB(255, 255, 0), 10);
                        rafgl_raster_draw_string(&raster, "You have been killed!", current_x+wiggle_offset_x+30, 150, rafgl_RGB(255, 0, 0), 10);
                        rafgl_raster_draw_raster(&raster, draw_tile, current_x2+wiggle_offset_x+350, 285);
                        wiggle_frames++;
                    } else {

                        rafgl_raster_draw_string(&raster, "Defeat!", current_x2 + 100, 50, rafgl_RGB(255, 0, 0), 14);
                        rafgl_raster_draw_string(&raster, "You have been killed!", current_x+30, 150, rafgl_RGB(255, 0, 0), 10);
                        rafgl_raster_draw_string(&raster, end_health_string, current_x2+20, 250, rafgl_RGB(255, 255, 0), 10);
                        rafgl_raster_draw_string(&raster, end_coins_string, current_x+20, 300, rafgl_RGB(255, 255, 0), 10);
                        rafgl_raster_draw_string(&raster, "Stats:", current_x, 200, rafgl_RGB(255, 255, 0), 10);
                        rafgl_raster_draw_raster(&raster, draw_tile, current_x2+350, 285);
                    }
                } else {

                    rafgl_raster_draw_string(&raster, "Defeat!", current_x2 + 100, 50, rafgl_RGB(255, 0, 0), 14);
                    rafgl_raster_draw_string(&raster, "You have been killed!", current_x+30, 150, rafgl_RGB(255, 0, 0), 10);
                    rafgl_raster_draw_string(&raster, end_health_string, current_x2+20, 250, rafgl_RGB(255, 255, 0), 10);
                    rafgl_raster_draw_string(&raster, end_coins_string, current_x+20, 300, rafgl_RGB(255, 255, 0), 10);
                    rafgl_raster_draw_string(&raster, "Stats:", current_x, 200, rafgl_RGB(255, 255, 0), 10);
                    rafgl_raster_draw_raster(&raster, draw_tile, current_x2+350, 285);
                }

                rafgl_raster_draw_string(&raster, try_again, dugme_x+27, 602, rafgl_RGB(0, 128, 0), 10);
                rafgl_raster_draw_string(&raster, exit_string, dugme_x+27+300, 602, rafgl_RGB(128, 0, 0), 10);

                /*
                rafgl_raster_draw_string(&raster, try_again, dugme_x+27, 602, rafgl_RGB(0, 128, 0), 10);
                rafgl_raster_draw_string(&raster, exit_string, dugme_x+27+300, 602, rafgl_RGB(128, 0, 0), 10);
                rafgl_raster_draw_string(&raster, "Defeat!", guide_x+60, 50, rafgl_RGB(255, 0, 0), 14);
                rafgl_raster_draw_string(&raster, "You have been killed!", guide_x+20, 150, rafgl_RGB(255, 0, 0), 10);
                rafgl_raster_draw_string(&raster, rezime, guide_x+10, 200, rafgl_RGB(255, 255, 0), 10);
                rafgl_raster_draw_string(&raster, end_health_string, guide_x+20, 250, rafgl_RGB(255, 255, 0), 10);
                rafgl_raster_draw_string(&raster, end_coins_string, guide_x+20, 300, rafgl_RGB(255, 255, 0), 10);
                //rafgl_raster_draw_rectangle(&raster, guide_x+20, guide_x+20, 100, 50, rafgl_RGB(255, 255, 255));
                */

            }

            for(y=0; y<raster_height; y++){
                yn = 1.0f*(y/raster_height);
                for(x=0;x<raster_width;x++){
                    xn = 1.0f*x/raster_width;
                    dist = rafgl_distance2D(cx,cy,x,y);
                    //proveravamo da li nas trenutni piksel pripada krugu,
                    //da bismo znali u koju ga bojimo boju
                    if(dist < cr){
                        //ovde kazemo da ukoliko pripada krugu da napravi interpolaciju
                        //izmedju boje kruga i boje pozadine,
                        //ali ovog puta smo za skalu iskoristili dist/cr
                        //nismo mogli da ostavimo samo dist za skalu, jer nam funkcija rafgl_distance2D()
                        //vraca pozitivne vrednosti, a mi hocemo da uzmemo u obzir i negtivne vrednosti,
                        //pa je potrebno podeliti sa poluprecnikom
                        pixel_at_m(raster, x, y) = rafgl_lerppix(circle, background, dist/cr);
                    }
                }
            }


        }

    } else {
        //racunanje u kom polju mape se nalazi mis
        //racunanje je objasnjeno na pocetku koda
        //klempovano izmedju 0 i world_sizea
        //kada ne bismo imali ovo klempovanje, samo bismo mogli da selektujemo i van worlda
        //selected_x = rafgl_clampi((game_data->mouse_pos_x + camx) / TILE_SIZE, 0, WORLD_SIZE - 1);
        //selected_y = rafgl_clampi((game_data->mouse_pos_y + camy) / TILE_SIZE, 0, WORLD_SIZE - 1);

        float speed = 175.0f;

        int cam_x_movement = 0;
        int cam_y_movement = 0;

        animation_running = 0;


        if (game_data->keys_down[RAFGL_KEY_W])
        {
            cam_y_movement = -1;
            direction = 3;
            animation_running = 1;
        }
        else if (game_data->keys_down[RAFGL_KEY_S])
        {
            cam_y_movement = 1;
            direction = 0;
            animation_running = 1;
        }

        if (game_data->keys_down[RAFGL_KEY_A])
        {
            cam_x_movement = -1;
            direction = 1;
            animation_running = 1;
        }
        else if (game_data->keys_down[RAFGL_KEY_D])
        {
            cam_x_movement = 1;
            direction = 2;
            animation_running = 1;
        }


        //ako zelimo da animiramo, tj kliknuto je nesto od wasd, dakle krecemo se, pa zato i hocemo da promenimo polozaj
        if(animation_running)
        {
            //hover frames je koliko frameova zelimo da stojimo na jednom spriteu, tj svaki sprite ce se zadrzati po 5 frameova
            //i tek kad hover padne na 0 mi cemo preci na sledecu animaciju
            if(hover_frames == 0)
            {
                //i samo kazemo ovo, tj kazemo da se kroz ove animacije krecemo na desno
                //i ako smo dosli do kraja, da se vratimo na pocetku tog reda
                //tj animation frame nam je x pozicija u jednom redu dokle smo stigli, kao x iz spritesheeta
                animation_frame = (animation_frame + 1) % 4;
                //kada bismo ovde stavili 1, menjali bismo animaciju kretanja u svakom frameu, pa bi nam bilo prebrzo
                hover_frames = 8;
            }
            else
            {
                //smanjujemo hover dok ne dodjemo do 0
                hit_hover--;
                hover_frames--;
            }

        }else{
            //character gleda u pravcu kamere ako se ne krece
            //hit_hover--;
            animation_frame = 0;
            direction = 0;
        }





        // ako idem dole ne mogu da idem levo ili desno
        if (cam_x_movement != 0 && cam_y_movement != 0)
        {

            cam_y_movement = 0;
        }

        // Pomeranje kamere
        camx += cam_x_movement * speed * delta_time;
        camy += cam_y_movement * speed * delta_time;

        // Clampovanje kamere
        camx = rafgl_clampi(camx, 0, (WORLD_SIZE - raster_width / TILE_SIZE) * TILE_SIZE);
        camy = rafgl_clampi(camy, 0, (WORLD_SIZE - raster_height / TILE_SIZE) * TILE_SIZE);

        // Sprite da sve vreme bude na sredini ekrana
        hero_pos_x = camx + raster_width / 2 - TILE_SIZE / 2;
        hero_pos_y = camy + raster_height / 2 - TILE_SIZE / 2;



        // ------------------- raster -------------------------
        /* izmeni raster */

        int x, y;

        float xn, yn;

        rafgl_pixel_rgb_t sampled, sampled2, resulting, resulting2, pahulja;


        for(y = 0; y < raster_height; y++)
        {
            yn = 1.0f * y / raster_height;
            for(x = 0; x < raster_width; x++)
            {
                xn = 1.0f * x / raster_width;

                //sampled = pixel_at_m(upscaled_doge, x, y);
                //sampled2 = rafgl_point_sample(&doge, xn, yn);

                //resulting = sampled;
                //resulting2 = sampled2;

                //resulting.rgba = rafgl_RGB(0, 0, 0);
                //resulting = sampled;

                //pixel_at_m(raster, x, y) = resulting;
                //pixel_at_m(raster2, x, y) = resulting2;

                /*if(pressed && rafgl_distance1D(location, y) < 3 && x > raster_width - 15)
                {
                    pixel_at_m(raster, x, y).rgba = rafgl_RGB(255, 0, 0);
                }*/

            }
        }
        // ----------------------------------- SCORE --------------------------------------------------------
        int coins_x = 10;
        int coins_y = 10;
        uint32_t coins_color = 0x0000FFFF;
        int font_size = 10;
        char coins_string[20];

        int health_x = 10;
        int health_y = 40;
        char health_string[20];

        snprintf(health_string, sizeof(health_string), "Health: %d", total_health);
        snprintf(coins_string, sizeof(coins_string), "Coins: %d", coins_collected);

        // ----------------------------------- SCORE --------------------------------------------------------


        // Tile na kome se nalazi karakter trenutno
        int character_tile_x = (hero_pos_x + TILE_SIZE / 2) / TILE_SIZE;
        int character_tile_y = (hero_pos_y + TILE_SIZE / 2) / TILE_SIZE;

        // ako se nalazi na tile-u koji ima coin onda ga pokupi i skloni sa rastera
        if (coin_pos[character_tile_y][character_tile_x] == 1)
        {
            coins_collected++;
            coin_pos[character_tile_y][character_tile_x] = 0;
            add_gold_flag = 1;

            //char colour
            char_got_hit_timer = 100;
            coin_bat_hit = 1;
            coin_hit = 1;


            // particles
            particle_active = 1;
            particle_spawn_x = character_tile_x;
            particle_spawn_y = character_tile_y;

            // pokreni pop animaciju
            pop_active = 1;
            pop_tile_x = character_tile_x;
            pop_tile_y = character_tile_y;
            pop_timer = 0.0f;
        }


        if (bat_pos[character_tile_y][character_tile_x] == 1)
        {
            total_health--;
            lose_health_flag = 1;
            bat_pos[character_tile_y][character_tile_x] = 0;

            //char colour
            coin_bat_hit = 1;
            bat_hit = 1;
            char_got_hit_timer = 100;

            bat_dead = 1;
            pop_tile_x = character_tile_x;
            pop_tile_y = character_tile_y;
            pop_timer = 0.0f;
        }

        if (pop_active || bat_dead){

            pop_timer += delta_time;


            float pop_progress = rafgl_clampf(pop_timer / pop_duration, 0.0f, 1.0f);

            // updateujem pop radius kvadratom
            pop_radius = pop_max_radius * (1.0f - (1.0f - pop_progress) * (1.0f - pop_progress));

            //provera kraj animacije isetovanje flaga
            if (pop_timer >= pop_duration)
            {
                pop_active = 0;
                bat_dead = 0;
            }
        }

        //na kraju samo pozovemo i renderovanje tog rastera
        render_tilemap(&raster);
        //rafgl_raster_draw_spritesheet(&raster, &hero, animation_frame, direction, hero_pos_x, hero_pos_y);
        //rafgl_raster_draw_spritesheet(&raster, &hero, animation_frame, direction, hero_pos_x - camx, hero_pos_y - camy);

        // ako smo udarili u slepog misa, oduzmi timer, ako je proslo zeljeno vreme vrati flag
        if(coin_bat_hit == 1 && char_got_hit_timer >= 0){
            if(char_got_hit_timer>0){
                char_got_hit_timer--;
            }else{
                coin_bat_hit = 0;
                coin_hit = 0;
            }

        }

        if(char_got_hit_timer == 0) bat_hit =0;


        if(hit_brojac%8 == 0 && coin_bat_hit == 1 && char_got_hit_timer != 0){
            if(coin_hit == 1){
                draw_sprite(&raster, &hero2, animation_frame, direction, hero_pos_x - camx, hero_pos_y - camy,2);
            }else{
                draw_sprite(&raster, &hero2, animation_frame, direction, hero_pos_x - camx, hero_pos_y - camy,1);
            }


        }else{
            rafgl_raster_draw_spritesheet(&raster, &hero2, animation_frame, direction, hero_pos_x - camx, hero_pos_y - camy);
        }
        hit_hover = 8;
        hit_brojac++;
        if(hit_brojac > 10000) hit_brojac = 1;
        //rafgl_raster_draw_spritesheet(&raster, &hero2, animation_frame, direction, hero_pos_x - camx, hero_pos_y - camy);

        uint32_t guide_color = 0x0000FFFF;
        font_size = 10;
        char guide_string[50];
        snprintf(guide_string, sizeof(guide_string), "Collect 10 golden coins!");

        uint32_t guide_color1 = 0xFF0000;
        font_size = 10;
        char guide_string1[50];
        snprintf(guide_string1, sizeof(guide_string1), "Beware of the bats!");

    // ------------------- skor tabla ---------------------------



        //rafgl_raster_draw_rectangle(&raster, rect_x - camx, rect_y - camy, rect_width, rect_height, rafgl_RGB(255, 0, 0));
        //rafgl_raster_draw_rectangle(&raster, camx + raster_width / 2 - TILE_SIZE / 2, camy + raster_height / 2 - TILE_SIZE / 2, 100, 100, rafgl_RGB(255, 0, 0));

        for (int y = rect_y + camy; y < rect_y - camy + rect_height; y++) {
            for (int x = rect_x + camx; x < rect_x - camx + rect_width; x++) {
                pixel_at_m(raster, x, y).rgba = rafgl_RGB(255,0,0);
            }
        }
    // ------------------- skor tabla end ------------------------------------
        rafgl_raster_draw_string(&raster, coins_string, coins_x, coins_y, coins_color, font_size);
        rafgl_raster_draw_string(&raster, health_string, health_x, health_y, 1000, font_size);

        if(guide_y <= raster_height + 20){
            rafgl_raster_draw_string(&raster, guide_string, guide_x, guide_y, guide_color, font_size);
            rafgl_raster_draw_string(&raster, guide_string1, guide_x+30, guide_y+30, 1000, font_size);
            guide_y = guide_y + 1;
        }


        // print +1
        if(add_gold_flag){
            if(gold_hover == 0){
                add_gold_flag = 0;
                gold_hover = 30;
            }else{
                gold_hover--;
                snprintf(add_gold_string, sizeof(add_gold_string), "+1");
                //printf("printaj %d\n", gold_hover);
                rafgl_raster_draw_string(&raster, add_gold_string, hero_pos_x- camx +40 , hero_pos_y - camy - 30, add_gold_color, 16);
            }
        }
        // print -1
        if(lose_health_flag){
            if(gold_hover == 0){
                lose_health_flag = 0;
                gold_hover = 30;
            }else{
                gold_hover--;
                snprintf(lose_health_string, sizeof(lose_health_string), "-1");
                //printf("printaj %d\n", gold_hover);
                rafgl_raster_draw_string(&raster, lose_health_string, hero_pos_x- camx +40 , hero_pos_y - camy - 30, 1000, 16);
            }
        }

        // particles -------------------------------------------------------------------

        int i, gen = 1, radius = 10, blood_gen = 1;
        float angle, particle_speed;
        if(particle_active == 1 && particle_timer>0)
        {
            //printf("usli smo.. ");
            //dokle god nam je i manje od max_particles i dokle god imamo nesto sto generisemo za taj frame ulazimo u for
            for(i = 0; (i < MAX_PARTICLES) && gen; i++)
            {
                //ako se partikal ne koristi, onda ga "ozivljavamo"
                //za zivot dobijemo nasumican broj izmedju 100 i 200
                //i kao pocetnu poziciju mu stavimo mesto gde je kliknuto

                if(particles[i].life <= 0)
                {
                    //printf("usli smo 222..");
                    particles[i].life = 50 * randf() + 50;
                    particles[i].x = particle_spawn_x + raster.width / 2 - TILE_SIZE;
                    particles[i].y = particle_spawn_y + raster.height / 2 - TILE_SIZE;

                    //ovde generisemo nasumicni ugao kretanja, u radijanima
                    //dakle imamo neki broj od 0 do 1 puta 2pi
                    //nasumicna brzina, gde nam je radius pocetna brzina
                    //koju mnozimo sa random oposegom od 0.3 do 0.7
                    //i dx i dy namestimo da bude cos ili sinus ugla puta brzina
                    //
                    //na taj nacin smo izgenerisali brzinu kruzno oko centra
                    //i samnjimo gen, koji nam je jedan od uslova za ulazak u ovu petlju
                    angle = randf() * M_PI *  2.0f;
                    particle_speed = ( 0.3f + 0.7 * randf()) * radius;
                    particles[i].dx = cosf(angle) * particle_speed;
                    particles[i].dy = sinf(angle) * particle_speed;
                    gen--;

                }
            }

        }else{
            particle_timer = 10;
            particle_active = 0;
        }

       // ---------------------------------------- kisa -------------------------------------------------

        if(coins_collected >= 8)
        {
            //printf("usli smo.. ");
            //dokle god nam je i manje od max_particles i dokle god imamo nesto sto generisemo za taj frame ulazimo u for
            for(i = 0; (i < MAX_PARTICLES) && gen; i++)
            {
                //ako se partikal ne koristi, onda ga "ozivljavamo"
                //za zivot dobijemo nasumican broj izmedju 100 i 200
                //i kao pocetnu poziciju mu stavimo mesto gde je kliknuto

                if(rain_particles[i].life <= 0)
                {
                    //printf("usli smo 222..");
                    rain_particles[i].life = 100 * randf() + 100;
                    rain_particles[i].x = 800*randf();
                    rain_particles[i].y = 0;

                    //ovde generisemo nasumicni ugao kretanja, u radijanima
                    //dakle imamo neki broj od 0 do 1 puta 2pi
                    //nasumicna brzina, gde nam je radius pocetna brzina
                    //koju mnozimo sa random oposegom od 0.3 do 0.7
                    //i dx i dy namestimo da bude cos ili sinus ugla puta brzina
                    //
                    //na taj nacin smo izgenerisali brzinu kruzno oko centra
                    //i samnjimo gen, koji nam je jedan od uslova za ulazak u ovu petlju
                    //angle = randf() * M_PI *  2.0f;
                    particle_speed = ( 0.3f + 0.7 * randf()) * radius;
                    //particles[i].dx = cosf(angle) * particle_speed;
                    rain_particles[i].dy = particle_speed;
                    gen--;

                }
            }

        }

        if(bat_hit == 1)
        {
            //printf("usli smo.. ");
            //dokle god nam je i manje od max_particles i dokle god imamo nesto sto generisemo za taj frame ulazimo u for
            for(i = 0; (i < MAX_PARTICLES) && blood_gen; i++)
            {
                //ako se partikal ne koristi, onda ga "ozivljavamo"
                //za zivot dobijemo nasumican broj izmedju 100 i 200
                //i kao pocetnu poziciju mu stavimo mesto gde je kliknuto

                if(blood_particles[i].life <= 0)
                {
                    //printf("usli smo 222..");
                    blood_particles[i].life = 15 * randf() + 1;
                    blood_particles[i].x = hero_pos_x - camx + randf() * TILE_SIZE;
                    blood_particles[i].y = hero_pos_y - camy;

                    //ovde generisemo nasumicni ugao kretanja, u radijanima
                    //dakle imamo neki broj od 0 do 1 puta 2pi
                    //nasumicna brzina, gde nam je radius pocetna brzina
                    //koju mnozimo sa random oposegom od 0.3 do 0.7
                    //i dx i dy namestimo da bude cos ili sinus ugla puta brzina
                    //
                    //na taj nacin smo izgenerisali brzinu kruzno oko centra
                    //i samnjimo gen, koji nam je jedan od uslova za ulazak u ovu petlju
                    //angle = randf() * M_PI *  2.0f;
                    particle_speed = ( 0.3f + 0.7 * randf()) * radius;
                    //particles[i].dx = cosf(angle) * particle_speed;
                    blood_particles[i].dy = particle_speed;
                    blood_gen--;

                }
            }

        }

        update_particles(delta_time);
        update_rain_particles(delta_time);
        update_blood_particles(delta_time);

        draw_particles(&raster);
        draw_rain_particles(&raster);
        draw_blood_particles(&raster);

        particle_timer--;
    }


}


void main_state_render(GLFWwindow *window, void *args)
{
    /* prikazi teksturu */
    rafgl_texture_load_from_raster(&texture, &raster);
    rafgl_texture_show(&texture, 0);
}


void main_state_cleanup(GLFWwindow *window, void *args)
{
    rafgl_raster_cleanup(&raster);
    rafgl_raster_cleanup(&raster2);
    rafgl_texture_cleanup(&texture);

}
