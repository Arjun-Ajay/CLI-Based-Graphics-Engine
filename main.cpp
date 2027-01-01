#include <iostream>
#include <cmath>
#include <windows.h>
#include <chrono>

using namespace std;

//CLI Sreen Size
int nScreenWidth = 120;			
int nScreenHeight = 40;

//Map Creation
string map;

//Map Size
int nMapHeight=16;
int nMapWidth=16;

void initMap() //Ensure the size matches the declared map height and width
{

	/*
		# -> Walls
		. -> Movable space
	*/

	//16x16 map
	map+="################"; //Row 1
	map+="#...#..........#"; //Row 2
	map+="#...#..........#"; //Row 3
	map+="#...#..........#"; //Row 4
	map+="#..............#"; //Row 5
	map+="#..............#"; //Row 6
	map+="#..............#"; //Row 7
	map+="#..............#"; //Row 8
	map+="#..............#"; //Row 9
	map+="#..............#"; //Row 10
	map+="#..............#"; //Row 11
	map+="#..............#"; //Row 12
	map+="#..............#"; //Row 13
	map+="#..............#"; //Row 14
	map+="#..............#"; //Row 15
	map+="################"; //Row 16
}

//Player Coords and Data
float fPlayerX=2.0f;
float fPlayerY=2.0f;
float fPlayerLOS_Angle=0.0f;

const float PI=3.14159265f;

float fFOV=PI/4; //45 degree FOV (360 deg / 4)
float fMaxDepth=16.0f;

int main()
{
    wchar_t *screen = new wchar_t[nScreenWidth*nScreenHeight]; //Wide character dtype used to support UNICODE
	HANDLE hConsole = CreateConsoleScreenBuffer(GENERIC_READ | GENERIC_WRITE, 0, NULL, CONSOLE_TEXTMODE_BUFFER, NULL);
	SetConsoleActiveScreenBuffer(hConsole);
	DWORD dwBytesWritten = 0; //Stores the size of the characters stored in the buffer

	initMap();

	auto tp1=chrono::system_clock::now();
	auto tp2=chrono::system_clock::now();

	//Game Loop
	while(true)
	{	
		//FPS
		tp2=chrono::system_clock::now();
		chrono::duration<float> elapsedTime=tp2-tp1;
		tp1=tp2;
		float fElapsedTime=elapsedTime.count();


		//PLAYER MOVEMENT CONTROLS
		//Turn Left
		if((GetAsyncKeyState('A') & 0x8000))
		{
			fPlayerLOS_Angle+=(0.8f)*fElapsedTime;
		} 
		
		//Turn right
		if((GetAsyncKeyState('D') & 0x8000))
		{
			fPlayerLOS_Angle-=(0.8f)*fElapsedTime;
		}

		//Move forward
		if((GetAsyncKeyState('W') & 0x8000))
		{
			fPlayerX+=sinf(fPlayerLOS_Angle)*5.0f*fElapsedTime;
			fPlayerY+=cosf(fPlayerLOS_Angle)*5.0f*fElapsedTime;

			//Collision check
			if (map[(int)fPlayerY*nMapWidth + (int)fPlayerX]=='#')
			{
				fPlayerX-=sinf(fPlayerLOS_Angle)*5.0f*fElapsedTime;
				fPlayerY-=cosf(fPlayerLOS_Angle)*5.0f*fElapsedTime;
			}
		}

		//Move backward
		if((GetAsyncKeyState('S') & 0x8000))
		{
			fPlayerX-=sinf(fPlayerLOS_Angle)*5.0f*fElapsedTime;
			fPlayerY-=cosf(fPlayerLOS_Angle)*5.0f*fElapsedTime;
			
			//Collision check
			if (map[(int)fPlayerY*nMapWidth + (int)fPlayerX]=='#')
			{
				fPlayerX+=sinf(fPlayerLOS_Angle)*5.0f*fElapsedTime;
				fPlayerY+=cosf(fPlayerLOS_Angle)*5.0f*fElapsedTime;
			}
		}

		//RAYCASTING
		for(int x=0;x<nScreenWidth;x++)
		{
			float fRaycastAngle=fPlayerLOS_Angle + fFOV / 2.0f - ((float)x / (float)nScreenWidth) * fFOV; //Calculating the approximate angle to cast the ray at
			
			float fDistanceToWall=0.0f;
			bool bHitWall=false;

			float fEyeX=sinf(fRaycastAngle); //Unit vector in X Direction (EAST)
			float fEyeY=cosf(fRaycastAngle); //Unit vector in Y Direction (SOUTH)

			while(!bHitWall && fDistanceToWall<fMaxDepth)
			{
				fDistanceToWall+=0.1f; //Increment distance till wall is hit
				
				//Calculating ray position wrt player
				int nTestX=(int)fPlayerX+(fEyeX*fDistanceToWall);
				int nTestY=(int)fPlayerY+(fEyeY*fDistanceToWall);

				if(nTestX<0 || nTestX>=nMapWidth || nTestY<0 || nTestY>=nMapHeight)
				{
					bHitWall=true;
					fDistanceToWall=fMaxDepth; //necessary so that wall shading logic dosent break
				}
				else
				{
					if(map[(nTestY*nMapWidth)+nTestX]=='#')
					{
						bHitWall=true;
					}
				}
			}

			int nCeiling=(nScreenHeight/2.0f)-nScreenHeight/fDistanceToWall;
			int nFloor=nScreenHeight-nCeiling;

			//Setting the shading
			short nShade=' ';
			if(fDistanceToWall<=fMaxDepth/4.0f)
			{
				nShade=0x2588; //Solid
			}
			else if(fDistanceToWall<fMaxDepth/3.0f)
			{
				nShade=0x2593; //High
			}
			else if(fDistanceToWall<fMaxDepth/2.0f)
			{
				nShade=0x2592; //Moderate
			}
			else if(fDistanceToWall<fMaxDepth)
			{
				nShade=0x2591; //Slight
			}
			else
			{
				nShade=' '; //Blank space
			}

			for(int y=0;y<nScreenHeight;y++)
			{
				if(y<nCeiling)
				{	//screen variable expects wide characters, so we use "L" as a prefix
					screen[y*nScreenWidth+x]=L' '; //Filling ceiling level with blank space
				}
				else if(y>=nCeiling && y<nFloor)
				{
					screen[y*nScreenWidth+x]=nShade; //Filling walls

				}
				else
				{
					float b=1.0f - (((float)y - nScreenHeight/2.0f)/ ((float)nScreenHeight/2.0f));
					//b value will be 1 at the mid of screen and will decrease to 0 by the bottom of the screen
					wchar_t nFloorShade=L'.';
					if (b<0.15) nFloorShade=L'#';
					else if (b<0.35) nFloorShade=L':';
					else if (b<0.65) nFloorShade=L'-';
					
					screen[y*nScreenWidth+x]=nFloorShade;//Fill Floor
				}
			}

			//Compass
			float heading=fmod(fPlayerLOS_Angle,2.0f*PI);
			//This normalises the angle to a full rotation

			if(heading<0.0f)
			{
				heading+=2.0f*PI; //Handles -ve value obtained when looking left
			}

			wchar_t compass=L' ';

			if(heading>=(PI*7.0f/4.0f) || heading < (PI/4.0f))
    		{ //Between 315 and 45 -> S
				compass = L'S';
			}
			else if(heading>=(PI/4.0f) && heading < (PI*3.0f/4.0f))
    		{ //Between 45 and 135 -> E
				compass = L'E';
			}
			else if(heading>=(PI*3.0f/4.0f) && heading < (PI*5.0f/4.0f))
    		{ //Between 135 and 225 -> N
				compass = L'N';
			}
			else
			{ //Bwteen 225 and 315 -> W
				compass = L'W';	
			}
			
			screen[0*nScreenHeight + nScreenWidth/2] = compass;
		}	

		screen[(nScreenHeight*nScreenWidth)-1] = L'\0';
		WriteConsoleOutputCharacterW(hConsole,screen,nScreenHeight*nScreenWidth,{0,0},&dwBytesWritten);

	}

    return 0;
}