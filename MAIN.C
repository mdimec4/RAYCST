/*
Written by: Mihael Dimec
Based on: https://lodev.org/cgtutor/raycasting.html 
Copyright (c) 2004-2021, Lode Vandevenne

All rights reserved.

Redistribution and use in source and binary forms, with or without modification, are permitted provided that the following conditions are met:

    * Redistributions of source code must retain the above copyright notice, this list of conditions and the following disclaimer.
    * Redistributions in binary form must reproduce the above copyright notice, this list of conditions and the following disclaimer in the documentation and/or other materials provided with the distribution.

THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS
"AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT
LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR
A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT OWNER OR
CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL,
EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO,
PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR
PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF
LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING
NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS
SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
*/

//#include <time.h>
#include <math.h>

#include "VGA.H"

#define mapWidth 24
#define mapHeight 24

void interrupt (*oldirq0)(void);
unsigned int old_divisor;
volatile unsigned long ticks60 = 0;
unsigned long last_tick = 0;


int is_running = 1;
int is_playing = 1;

double posX = 22.0, posY = 11.5;
double dirX = -1.0, dirY = 0;
double planeX = 0, planeY = 0.66;

int worldMap[mapWidth][mapHeight]=
{
  {4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,7,7,7,7,7,7,7,7},
  {4,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,7,0,0,0,0,0,0,7},
  {4,0,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,7},
  {4,0,2,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,7},
  {4,0,3,0,0,0,0,0,0,0,0,0,0,0,0,0,7,0,0,0,0,0,0,7},
  {4,0,4,0,0,0,0,5,5,5,5,5,5,5,5,5,7,7,0,7,7,7,7,7},
  {4,0,5,0,0,0,0,5,0,5,0,5,0,5,0,5,7,0,0,0,7,7,7,1},
  {4,0,6,0,0,0,0,5,0,0,0,0,0,0,0,5,7,0,0,0,0,0,0,8},
  {4,0,7,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,7,7,7,1},
  {4,0,8,0,0,0,0,5,0,0,0,0,0,0,0,5,7,0,0,0,0,0,0,8},
  {4,0,0,0,0,0,0,5,0,0,0,0,0,0,0,5,7,0,0,0,7,7,7,1},
  {4,0,0,0,0,0,0,5,5,5,5,0,5,5,5,5,7,7,7,7,7,7,7,1},
  {6,6,6,6,6,6,6,6,6,6,6,0,6,6,6,6,6,6,6,6,6,6,6,6},
  {8,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,4},
  {6,6,6,6,6,6,0,6,6,6,6,0,6,6,6,6,6,6,6,6,6,6,6,6},
  {4,4,4,4,4,4,0,4,4,4,6,0,6,2,2,2,2,2,2,2,3,3,3,3},
  {4,0,0,0,0,0,0,0,0,4,6,0,6,2,0,0,0,0,0,2,0,0,0,2},
  {4,0,0,0,0,0,0,0,0,0,0,0,6,2,0,0,5,0,0,2,0,0,0,2},
  {4,0,0,0,0,0,0,0,0,4,6,0,6,2,0,0,0,0,0,2,2,0,2,2},
  {4,0,6,0,6,0,0,0,0,4,6,0,0,0,0,0,5,0,0,0,0,0,0,2},
  {4,0,0,5,0,0,0,0,0,4,6,0,6,2,0,0,0,0,0,2,2,0,2,2},
  {4,0,6,0,6,0,0,0,0,4,6,0,6,2,0,0,5,0,0,2,0,0,0,2},
  {4,0,0,0,0,0,0,0,0,4,6,0,6,2,0,0,0,0,0,2,0,0,0,2},
  {4,4,4,4,4,4,4,4,4,4,1,1,1,2,2,2,2,2,2,3,3,3,3,3}
};

void interrupt newirq0(void)
{
  ticks60++;

  (*oldirq0)();

}
unsigned int read_pit_channel0_divisor(void)
{
  unsigned char low, high;
  unsigned int count;

  outportb(0x43, 0xC2); /* latch channel 0 */
  low = inportb(0x40);
  high = inportb(0x40);
  count = (unsigned int)high << 8 | low;
  if (count == 0) count = 0x10000; /* hardware returns 0 for 65536 */
  return count;
}

void init_timer(void)
{
  unsigned int divisor = 1193182UL / 60;
  if (divisor == 0) divisor = 1;
  disable();
  old_divisor = read_pit_channel0_divisor();
  oldirq0 = getvect(0x08);
  setvect(0x08, newirq0);
  /*program PIT*/
  outportb(0x43, 0x36); /* not 0x34 */
  outportb(0x40, divisor & 0xFF);
  outportb(0x40, (divisor >> 8) & 0xFF);
  enable();
}

void restore_bios_timer(void)
{
  disable();
  setvect(0x08, oldirq0);
  /*program PIT*/
  outportb(0x43, 0x36);
  outportb(0x40, old_divisor & 0xFF);
  outportb(0x40, (old_divisor >> 8) & 0xFF);
  enable();
}

void game_input(unsigned long diff)
{
  int ch, sc;
  double oldDirX, oldPlaneX;

  double moveSpeed, rotSpeed;

  if (!kbhit())
    return;

  moveSpeed = ((double) diff) * (5.0/60.0);
  rotSpeed = ((double) diff) * (3.0/60.0);

   ch = getch();
   if (ch == 0 || ch == 0xE0) /*extended key: next getch is scan code */
   {
     sc = getch();
     //if (sc == 72) // arrow up
     //{

     //}
     //else if (sc == 80) // arrow down
     //{
     //}
   }
   else
   {
    if (ch == 'w' || ch == 'W')
    {
      if(!worldMap[(int)(posX + dirX * moveSpeed)][(int)posY]) posX += dirX * moveSpeed;
      if(!worldMap[(int)posX][(int)(posY + dirY * moveSpeed)]) posY += dirY * moveSpeed;
    }
    else if (ch == 's'|| ch == 'S')
    {
      if(!worldMap[(int)(posX - dirX * moveSpeed)][(int)posY]) posX -= dirX * moveSpeed;
      if(!worldMap[(int)posX][(int)(posY - dirY * moveSpeed)]) posY -= dirY * moveSpeed;
    }
    else if (ch == 'a'|| ch == 'A')
    {
	    //both camera direction and camera plane must be rotated
      oldDirX = dirX;
      dirX = dirX * cos(rotSpeed) - dirY * sin(rotSpeed);
      dirY = oldDirX * sin(rotSpeed) + dirY * cos(rotSpeed);
      oldPlaneX = planeX;
      planeX = planeX * cos(rotSpeed) - planeY * sin(rotSpeed);
      planeY = oldPlaneX * sin(rotSpeed) + planeY * cos(rotSpeed);
    }
    else if (ch == 'd'|| ch == 'D')
    {
      //both camera direction and camera plane must be rotated
      oldDirX = dirX;
      dirX = dirX * cos(-rotSpeed) - dirY * sin(-rotSpeed);
      dirY = oldDirX * sin(-rotSpeed) + dirY * cos(-rotSpeed);
      oldPlaneX = planeX;
      planeX = planeX * cos(-rotSpeed) - planeY * sin(-rotSpeed);
      planeY = oldPlaneX * sin(-rotSpeed) + planeY * cos(-rotSpeed);
    }
    else if (ch == 27) /*ESC key*/
    {
      is_running = 0;
    }
   }
}


void game_update(unsigned long diff)
{

}

void game_draw(void)
{
  double cameraX, rayDirX, rayDirY;

  //length of ray from current position to next x or y-side
  double sideDistX;
  double sideDistY;

  int x, mapX, mapY;

  //what direction to step in x or y-direction (either +1 or -1)
  int stepX;
  int stepY;

  //length of ray from one x or y-side to next x or y-side
  double deltaDistX;
  double deltaDistY;
  double perpWallDist;
  int hit;
  int side; //was a NS or a EW wall hit?
  int drawStart;
  int drawEnd;
  int lineHeight;
  unsigned char color;

  clear_vga(0x00);

  for (x = 0; x < SCREEN_WIDTH; x++)
  {
      //calculate ray position and direction
      cameraX = 2 * x / (double)SCREEN_WIDTH - 1; //x-coordinate in camera space
      rayDirX = dirX + planeX * cameraX;
      rayDirY = dirY + planeY * cameraX;

      //which box of the map we're in
      mapX = (int)posX;
      mapY = (int)posY;

      //length of ray from one x or y-side to next x or y-side
      deltaDistX = (rayDirX == 0) ? 1e30 : fabs(1.0 / rayDirX);
      deltaDistY = (rayDirY == 0) ? 1e30 : fabs(1.0 / rayDirY);


      hit = 0; //was there a wall hit?

      //calculate step and initial sideDist
      if (rayDirX < 0)
      {
        stepX = -1;
        sideDistX = (posX - mapX) * deltaDistX;
      }
      else
      {
        stepX = 1;
        sideDistX = (mapX + 1.0 - posX) * deltaDistX;
      }
      if (rayDirY < 0)
      {
        stepY = -1;
        sideDistY = (posY - mapY) * deltaDistY;
      }
      else
      {
        stepY = 1;
        sideDistY = (mapY + 1.0 - posY) * deltaDistY;
      }

      //perform DDA
      while (hit == 0)
      {
        //jump to next map square, either in x-direction, or in y-direction
        if (sideDistX < sideDistY)
        {
          sideDistX += deltaDistX;
          mapX += stepX;
          side = 0;
        }
        else
        {
          sideDistY += deltaDistY;
          mapY += stepY;
          side = 1;
        }
        //Check if ray has hit a wall
        if (worldMap[mapX][mapY] > 0) hit = 1;
      }

	    //Calculate distance projected on camera direction (Euclidean distance would give fisheye effect!)
      if (side == 0)
        perpWallDist = (mapX - posX + (1 - stepX) / 2.0) / rayDirX;
      else
        perpWallDist = (mapY - posY + (1 - stepY) / 2.0) / rayDirY;

      if (perpWallDist < 0.001)
        perpWallDist = 0.001;

	    //Calculate height of line to draw on screen
      lineHeight = (int)(SCREEN_HEIGHT / perpWallDist);

      //calculate lowest and highest pixel to fill in current stripe
      drawStart = -lineHeight / 2 + SCREEN_HEIGHT / 2;
      if(drawStart < 0)drawStart = 0;
      drawEnd = lineHeight / 2 + SCREEN_HEIGHT / 2;
      if(drawEnd >= SCREEN_HEIGHT)drawEnd = SCREEN_HEIGHT - 1;

      if (side == 0)
      {
        switch(worldMap[mapX][mapY])
        {
          case 1:  color = 12;  break; //red
          case 2:  color = 10;  break; //green
          case 3:  color = 9;   break; //blue
          case 4:  color = 15;  break; //white
          default: color = 14; break; //yellow
        }
      }
      else
      {
        switch(worldMap[mapX][mapY])
        {
          case 1:  color = 4;  break; // red
          case 2:  color = 2;  break; //green
          case 3:  color = 1;   break; //blue
          case 4:  color = 7;  break; //white
          default: color = 6; break; //yellow
        }
      }

      draw_rectangle(x, drawStart, 1, drawEnd - drawStart + 1, color);
  }


  display();
}

void game_loop(void)
{
  is_running = 1;
  is_playing = 1;

  // TODO Init game

  while (is_running && is_playing)
  { 
    unsigned long diff;

    while (ticks60 == last_tick);
    diff = ticks60 - last_tick;
    last_tick = ticks60;

    if (diff > 3)
      diff = 1;

    game_input(diff);
    game_update(diff);
    game_draw();
  }

  if (!is_playing)
    getch();
}

int main(void)
{
  /* srand((unsigned)time(NULL)); */
  vga_setup();
  init_timer();

  game_loop();

  restore_bios_timer();
  vga_restore();

  return 0;
}