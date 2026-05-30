/***************************************************************************
*   Copyright (C) 2005 by root   *
*   root@bugger   *
*                                                                         *
*   This program is free software; you can redistribute it and/or modify  *
*   it under the terms of the GNU General Public License as published by  *
*   the Free Software Foundation; either version 2 of the License, or     *
*   (at your option) any later version.                                   *
*                                                                         *
*   This program is distributed in the hope that it will be useful,       *
*   but WITHOUT ANY WARRANTY; without even the implied warranty of        *
*   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the         *
*   GNU General Public License for more details.                          *
*                                                                         *
*   You should have received a copy of the GNU General Public License     *
*   along with this program; if not, write to the                         *
*   Free Software Foundation, Inc.,                                       *
*   59 Temple Place - Suite 330, Boston, MA  02111-1307, USA.             *
***************************************************************************/
#include <stdlib.h>

#include "functions.h"
#include <emmintrin.h>

//Yuk, global vars.
unsigned int cells_array[81]; //store cells
unsigned int pos_array[81]; // store possibilities
//unsigned int masktable[1024]; //lookuptable for single...
unsigned int BIT[9]={1,2,4,8,16,32,64,128,256};

// NEW NEW NEW NEW
//for each object, store a bit array reflecting the possibilities for each number.
//unsigned int block_masks[9][9]; // block[0][0] should reflect the possibilities for all 1's in block 0.
//unsigned int row_masks[9][9];
//unsigned int column_masks[9][9];

unsigned int cell_to_block_index[81]; //map a cell to the index within the block
unsigned int cell_to_row_index[81];
unsigned int cell_to_column_index[81];

// NEW NEW NEW NEW

unsigned int cell_to_block[81];
unsigned int cell_to_row[81];
unsigned int cell_to_column[81];

unsigned int blocks[9][9];
unsigned int rows[9][9];
unsigned int columns[9][9];
unsigned puzzle[81];
int cells_left=0;

unsigned bit_c[0x3FE];
unsigned bit_c_s[0x3FE];

struct counters suso_count = {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0};

char puz[100];

// some short functions for easy calculations
int getrow(int x) { return(x/9);}
int getcolumn(int x) { return(x % 9);}
int int3(int x) { return( x/3);}
int mod3(int x) { return( x % 3 );}
int getblock(int x) { return(int3(getrow(x))*3 + int3(getcolumn(x)));}

unsigned xy_wing_intercept(unsigned a, unsigned b) //calculate the area covered by both a and b
{
  unsigned x;
  unsigned row_a,column_a,block_a,row_b,column_b,block_b;
  unsigned cell;
  unsigned result=0;

  block_a = cell_to_block[a];
  row_a = cell_to_row[a];
  column_a = cell_to_column[a];

  //calculate mask
  unsigned mask = (pos_array[a] & pos_array[b]) ^ 0x3FE;

  //calculate row & column for b
  row_b = cell_to_row[b];
  column_b = cell_to_column[b];
  block_b = cell_to_block[b];

  for (x=0;x<9;x++)
  {
    cell = blocks[block_a][x]; //current cell from block
    if (!cells_array[cell])
    { //Cell is not solved ?
      if (cell_to_row[cell] == row_b)
      { //cell is in the same row as b
        result += doAND(cell,mask);
      }
      else if (cell_to_column[cell] == column_b)
      { //cell is in the same column as b
        result += doAND(cell,mask);
      }
    };
    cell = rows[row_a][x]; //current cell from block
    if (!cells_array[cell])
    { //Cell is not solved ?
      if (cell_to_block[cell] == block_b)
      { //cell is in the same block as b
        result += doAND(cell,mask);
      }
      else if (cell_to_column[cell] == column_b)
      { //cell is in the same column as b
        result += doAND(cell,mask);
      }
    };
    cell = columns[column_a][x]; //current cell from block
    if (!cells_array[cell])
    { //Cell is not solved ?
      if (cell_to_block[cell] == block_b)
      { //cell is in the same block as b
        result += doAND(cell,mask);
      }
      else if (cell_to_row[cell] == row_b)
      { //cell is in the same row as b
        result += doAND(cell,mask);
      }
    };
  }
  return(result);
}

// would the reverse be faster? Might save a few checks.
// reverse = assume false, test for being true.
unsigned is_related(unsigned a, unsigned b)
{
  //check if two cells are related in any way.
  unsigned result = 0; //default 'false'

  if ( (cell_to_row[a] == cell_to_row[b]) || //same row
       (cell_to_column[a] == cell_to_column[b]) || //same column
       (cell_to_block[a] == cell_to_block[b]) )
  { //same block
    result = 1; // unrelated
  }
  return(result);
}

//old one, assuming true
//unsigned is_related2(unsigned a, unsigned b)
//{
//  //check if two cells are related in any way.
//  unsigned result = 1; //default 'true'
//
//  if ( (cell_to_row[a] != cell_to_row[b]) && //not in the same row
//       (cell_to_column[a] != cell_to_column[b]) && //not in the same column
//       (cell_to_block[a] != cell_to_block[b]) )
//  { //not in the same block
//    result = 0; // unrelated
//  }
//  return(result);
//}

unsigned xy_wing(void)
{
  unsigned x=0,y=0,z=0;
  unsigned result=0;

  unsigned two[81];
  unsigned column=0,row=0,block=0;
  unsigned cell;
  unsigned index=0;

  for (z=0;z<81;z++)
  {
    if (bit_c[pos_array[z]] == 2)
    {
      two[index++]=z;
    }
  }
  unsigned zy,zx,yx;

  if (index<3) return(0); //exit, no use continuing.

  for (z=0;z<(index-2) && !result;z++)
  {
    for (y=z+1;y<(index-1) && !result;y++)
    {
      zy = is_related(two[z],two[y]);
      for (x=y+1;x<(index) && !result;x++)
      {
        // check relations. One combo must be unrelated, whilst the others are related.
        // Simple check first : the XOR trick...
        if (pos_array[two[z]] ^ pos_array[two[y]] ^ pos_array[two[x]]) continue; //they must cancel out each other
        zx = is_related(two[z],two[x]);
        yx = is_related(two[y],two[x]);
        //now, one pair must be unrelated, whilst the others are.
        //Yes, another bit trick ! :)
        unsigned trick = (zy << 2) | (zx << 1) | (yx);
        if (bit_c[trick] != 2) continue; //Only one pair may be unrelated.
        if (!zy)
        {				// z & y are unrelated
          //cross z&y
          result = xy_wing_intercept(two[z],two[y]);
        }
        else if (!zx)
        { // z & x are unrelated
          //cross z&x
          result = xy_wing_intercept(two[z],two[x]);
        }
        else
        {          // y & x are unrelated
          //cross y&x
          result = xy_wing_intercept(two[y],two[x]);
        }
      }
    }
  }

  return(result);
}

unsigned find_conjugated_pair(unsigned *arr, unsigned number, unsigned a, unsigned *b)
{
  unsigned result=0;
  unsigned found[9];
  unsigned found_i=0;
  unsigned x=0,y=0;

  for (x=0;x<9;x++)
  {
    if (pos_array[*(arr + x)] & number)
    {
      found[found_i++]=x;
    }
  }
  if (found_i == 2)
  {
    //pair found for this number
    if (a==*(arr+found[0]))
    {
      *b=*(arr+found[1]);
    }
    else
    {
      *b=*(arr+found[0]);
    }
    result=1;
  }
  return(result);
}

unsigned check_pairs(unsigned max, unsigned *pairs, unsigned *obj)
{
  unsigned x=0,y=0;
  unsigned arr[16]; // 16 is a lot faster than 100. 100 is a lot safer though...
  unsigned result=0;
  for (x=0;x<16;x++) arr[x]=0;
  for (x=0;x<9;x++) arr[ *( pairs + *(obj+x) ) ]++;

  // gotta check everything in pairs. So 1&2, 3&4, 5&6 etc etc.
  for (x=1;x<=max;x++)
  {
    if (arr[x*2] > 1)
    {
      return(x*2);
    }
    else if (arr[x*2-1] > 1)
    {
      return(x*2-1);
    }
  }
  return(result);
}

unsigned check_pairs_cell(unsigned max,unsigned *pairs, unsigned cell)
{
  unsigned x=0,y=0;
  unsigned result=0;
  unsigned column=0,row=0,block=0;
  unsigned arr[20];

  column=cell_to_column[cell];
  block=cell_to_block[cell];
  row=cell_to_row[cell];

  for (x=0;x<20;x++) arr[x]=0;

  for (y=0;y<9;y++)
  {
    arr[ *(pairs + rows[row][y]) ]++;
    arr[ *(pairs + columns[column][y]) ]++;
    arr[ *(pairs + blocks[block][y]) ]++;
  }

  // if both values for a pair are 'visible', return true
  for (x=1;x<=max;x++)
  {
    if (arr[x*2] && arr[x*2-1])
    {
      result=1;
    }
  }

  return(result);
}

unsigned coloring(void)
{
  unsigned x=0,y=0,z=0;
  unsigned a=0,b=0;
  unsigned number=0,changed = 0;
  unsigned pairs[81];
  unsigned curpos[81]; //just the current possibilities...
  unsigned result=0;

  unsigned first;

  //	suso_count.total_coloring++;

  for (z=1;z<10;z++) //each number...
  {
    number=(1<<z);
    //reset pairs array
    for (x=0;x<81;x++)
    {
      pairs[x]=0;
      curpos[x] = (pos_array[x] & number);
    }
    first = 0;
    changed = 1;
    while (changed)
    { //loop untill we cannot find any pairs anymore, and no change in colour can be made.
      changed=0;
      for (y=0;y<81;y++)
      {
        if (!curpos[y]) continue; //skip solved cells

        unsigned column=0,row=0,block=0;
        column=cell_to_column[y];
        block=cell_to_block[y];
        row=cell_to_row[y];

        if (find_conjugated_pair(rows[row], number, y, &b))
        {
          //y is a one of a pair in this row.
          //if either y or b is set to a number, choose the opposite for the other.
          //first is the main 'set' counter here.
          if ((pairs[b] == 0 && pairs[y] != 0) || (pairs[y] == 0 && pairs[b] != 0))
          { //one of the two zero, but not the other ?
            if (pairs[b] == 0)
            { //pairs[b] == 0, so choose the opposite of y
              pairs[b] = ((pairs[y] & 1) ? pairs[y]+ 1 : pairs[y]- 1);
            }
            else
            { // pairs[y] == 0, so choose the opposite of b
              pairs[y] = ((pairs[b] & 1) ? pairs[b]+ 1 : pairs[b]- 1);
            }
            changed=1; //whatever happens, something changes :)
          }
          else if ((pairs[b] == 0) && (pairs[y] == 0))
          { //both zero ? New set.
            //choose the next 'set' numbers.
            first++; //first set value is actually '1' !
            pairs[y]=first*2-1;
            pairs[b]=first*2;
            changed=1; //whatever happens, something changes :)
          }
          else
          { //both have values. Check if they are from the same set...
            if (((pairs[b]-1)>>1) != ((pairs[y]-1)>>1))
            {//strongly linked cells, same set ?
              changed=1; //something will change colour, so run through the main loop once more.
              if (pairs[y] > pairs[b])
              { //y must be corrected to the set of b
                pairs[y] = ((pairs[b] & 1) ? pairs[b]+ 1 : pairs[b]- 1);
              }
              else
              { //b must be corrected to the set of y
                pairs[b] = ((pairs[y] & 1) ? pairs[y]+ 1 : pairs[y]- 1);
              }
            }
          }
        }
        if (find_conjugated_pair(columns[column], number, y, &b))
        {
          //x is a one of a pair in this row.
          if ((pairs[b] == 0 && pairs[y] != 0) || (pairs[y] == 0 && pairs[b] != 0))
          { //one of the two zero, but not the other ?
            if (pairs[b] == 0)
            { //b == 0, so choose the opposite of y
              pairs[b] = ((pairs[y] & 1) ? pairs[y]+ 1 : pairs[y]- 1);
            }
            else
            { // y == 0, so choose the opposite of b
              pairs[y] = ((pairs[b] & 1) ? pairs[b]+ 1 : pairs[b]- 1);
            }
            changed=1; //whatever happens, something changes :)
          }
          else if ((pairs[b] == 0) && (pairs[y] == 0))
          { //both zero ?
            //choose the next 'set' numbers.
            first++; //first set value is actually '1' !
            pairs[y]=first*2-1;
            pairs[b]=first*2;
            changed=1; //whatever happens, something changes :)
          }
          else
          { //both have values. Check if they are from the same set...
            if (((pairs[b]-1)>>1) != ((pairs[y]-1)>>1))
            {//strongly linked cells, same set ?
              changed=1; //something will change colour, so run through the main loop once more.
              if (pairs[y] > pairs[b])
              { //y must be corrected to the set of b
                pairs[y] = ((pairs[b] & 1) ? pairs[b]+ 1 : pairs[b]- 1);
              }
              else
              { //b must be corrected to the set of y
                pairs[b] = ((pairs[y] & 1) ? pairs[y]+ 1 : pairs[y]- 1);
              }
            }
          }
        }
        if (find_conjugated_pair(blocks[block], number, y, &b))
        {
          //x is a one of a pair in this row.
          if ((pairs[b] == 0 && pairs[y] != 0) || (pairs[y] == 0 && pairs[b] != 0))
          { //one of the two zero, but not the other ?
            if (pairs[b] == 0)
            { //b == 0, so choose the opposite of y
              pairs[b] = ((pairs[y] & 1) ? pairs[y]+ 1 : pairs[y]- 1);
            }
            else
            { // y == 0, so choose the opposite of b
              pairs[y] = ((pairs[b] & 1) ? pairs[b]+ 1 : pairs[b]- 1);
            }
            changed=1; //whatever happens, something changes :)
          }
          else if ((pairs[b] == 0) && (pairs[y] == 0))
          { //both zero ?
            //choose the next 'set' numbers.
            first++; //first set value is actually '1' !
            pairs[y]=first*2-1;
            pairs[b]=first*2;
            changed=1; //whatever happens, something changes :)
          }
          else
          { //both have values. Check if they are from the same set...
            if (((pairs[b]-1)>>1) != ((pairs[y]-1)>>1))
            {//strongly linked cells, same set ?
              changed=1; //something will change colour, so run through the main loop once more.
              if (pairs[y] > pairs[b])
              { //y must be corrected to the set of b
                pairs[y] = ((pairs[b] & 1) ? pairs[b]+ 1 : pairs[b]- 1);
              }
              else
              { //b must be corrected to the set of y
                pairs[b] = ((pairs[y] & 1) ? pairs[y]+ 1 : pairs[y]- 1);
              }
            }
          }
        }
      }// end for y
    } //end while changed
    //check the pairs array

// printf("*%d*\n",z);
// for (y=0;y<81;y++) {
//   if (pairs[y]) {
//     printf("|%02d",pairs[y]);
//   } else printf("|..");
//   if ((y+1)%9 == 0) printf("\n");
// }
// printf("*%d*\n",z);

    for (y=0;y<9;y++)
    {
      unsigned value=0;
      value = check_pairs(first,pairs,rows[y]);
      if (value)
      {
        // found something.
        value=((value & 1) ? value +1: value -1);
        for (x=0;x<81;x++) //value can't be the 'true' value
        {
          // Maybe set the other value to true, instead of filtering this one
          if (pairs[x] == value)
          {
            result += setcell(x,z);
          }
        }
        return(result);
      }
      value = check_pairs(first,pairs,columns[y]);
      if (value)
      {
        // found something. value must be false, so the other must be true
        value=((value & 1) ? value +1: value -1);
        for (x=0;x<81;x++) //value can't be the 'true' value
        {
          // Maybe set the other value to true, instead of filtering this one
          if (pairs[x] == value)
          {
            result += setcell(x,z);
          }
        }
        return(result);
      }
      value = check_pairs(first,pairs,blocks[y]);
      if (value)
      {
        // found something.
        value=((value & 1) ? value +1: value -1);
        for (x=0;x<81;x++) //value can't be the 'true' value
        {
          // Maybe set the other value to true, instead of filtering this one
          if (pairs[x] == value)
          {
            result += setcell(x,z);
          }
        }
        return(result);
      }
    }
    // no double values found. Check exclusion, no weak links.
    for (y=0;y<81;y++)
    {
      if (!curpos[y]) continue; //skip if cell doesn't have 'z' as a possibility
      if (!pairs[y])
      {					//cell does not participate in a pair.
        //now what ?
        if (check_pairs_cell(first,pairs,y))
        { //check exclusion
          //this cell can't have 'z' as a possibility
          result += doAND(y,(number ^ 0x3FE));
        }
      }
    }
    //multicolour weak links : two sets may be weakly linked
    //(1 colour of each set shares the same block/row/column)
    //Any cell covered by the two other values of those sets is false.

    unsigned column=0,row=0,block=0;
    unsigned arr[20];

    for (x=1;(x<=(first*2)) && (!result);x++)
    { //run through all colours of all sets.
      //reset array.
      for (a=0;a<20;a++) arr[a]=0;
      //gather data for this colour 'x'
      for (y=0;y<81;y++)
      {
        if (pairs[y] != x) continue; //just check cells coloured with the current set.

        column=cell_to_column[y];
        block=cell_to_block[y];
        row=cell_to_row[y];

        for (a=0;a<9;a++)
        {
          if (y != rows[row][a]) arr[ *(pairs + rows[row][a]) ]++;
          if (y != columns[column][a]) arr[ *(pairs + columns[column][a]) ]++;
          if (y != blocks[block][a]) arr[ *(pairs + blocks[block][a]) ]++;
        }
      }
      //check data
      for (a=1;a<=first;a++)
      { //run through all sets.
        if (arr[a*2] && arr[a*2-1])
        {
          //colour 'x' can see both colours of set 'a'.
          unsigned value=((x & 1) ? x +1: x -1);
          for (y=0;y<81;y++) //any cell set to 'value' must be true
          {
            if (pairs[y] == value)
            {
              result += setcell(y,z);
            }
          }
        }
      }
    }

  } //end for z
  //	if (!result) suso_count.missed_coloring++;
  return(result);
}

unsigned find_combo(unsigned *indices,unsigned indices_size, unsigned combo,unsigned size, unsigned level, unsigned pos)
{
  unsigned x=0,y=0;
  unsigned result=0;
  unsigned mask_and=0x3FE; // value is 'AND'ed, so start with ones.
  unsigned mask_or=0;
  for (x=pos;x<(indices_size-(size-level-1));x++)
  {
    combo |= (1<<x);	//I'm not interested in the order of the values, just which ones
    //And besides, oh, nevermind :)
    if (level == (size - 1))
    {
      //do all the checks that are neccesary
      //OR combo first. Easier.
      mask_or=0;
      for (y=0;y<(indices_size);y++)
      {
        if (combo & (1<<y))
        {
          mask_or |= pos_array[indices[y]];
        }
      }
      if (bit_c[mask_or] == size)
      {
        unsigned nmask = mask_or ^ 0x3FE;
        //debug stuff
        /*				printf("find_combo found an %i-OR-combo :",size);
        				for (y=0;y<9;y++) {
        					if (combo & (1<<y)) printf(" %i",indices[y]);
        				}
        				printf("\n"); // end debug*/
        for (y=0;y<indices_size;y++)
        {
          if (!(combo & (1<<y)))
          { //if cell not in combo
            result += doAND(indices[y],nmask);
          }
        }
        // RETURN NOW if result
        if (result) return(result);
      }
    }
    else
    {
      result += find_combo(indices,indices_size,combo,size,(level+1),(x+1));
      // RETURN NOW if result
      if (result) return(result);
    }
    combo ^= (1<<x); // turn this bit off again :)
  }
  return result;
}

unsigned find_combos(unsigned max_size)
{
  unsigned x=0,y=0,z=0;
  unsigned combo=0;
  unsigned indices[10];
  unsigned indices_size=0;
  unsigned result=0;
  unsigned *pu;

  //	suso_count.total_combos++;

  for (z=0;(z<9) && (!result);z++)
  {
    pu = rows[z];
    //first, setup an array with indices to cells that have NOT been solved.
    y=0;
    for (x=0;x<9;x++)
    {
      if (!cells_array[pu[x]])
      {
        indices[y]=pu[x]; // setup an array with cell indices
        y++;
      }
    }
    indices_size=y;
    if (!indices_size) continue;
    y=2;
    result=0;
    //Combo size to check is always one less than the number of indices to combine.
    //while ((!result) && (y<(indices_size-1))) {
    while ((!result) && (y<(indices_size-1)) && (y<(max_size)))
    {
      //printf("Checking row %i for %i-combo's...\n",z,y);
      result += find_combo(indices,indices_size,combo,y,0,0);
      y++;
    }
  }
  for (z=0;(z<9) && (!result);z++)
  {
    pu = columns[z];
    //first, setup an array with indices to cells that have NOT been solved.
    y=0;
    for (x=0;x<9;x++)
    {
      if (!cells_array[pu[x]])
      {
        indices[y]=pu[x]; // setup an array with cell indices
        y++;
      }
    }
    indices_size=y;
    if (!indices_size) continue;
    y=2;
    result=0;
    //Combo size to check is always one less than the number of indices to combine.
    //while ((!result) && (y<(indices_size-1))) {
    while ((!result) && (y<(indices_size-1)) && (y<(max_size)))
    {
      //while ((!result) && (y<5)) {
      //printf("Checking column %i for %i-combo's...\n",z,y);
      result += find_combo(indices,indices_size,combo,y,0,0);
      y++;
    }
  }
  for (z=0;(z<9) && (!result);z++)
  {
    pu = blocks[z];
    //first, setup an array with indices to cells that have NOT been solved.
    y=0;
    for (x=0;x<9;x++)
    {
      if (!cells_array[pu[x]])
      {
        indices[y]=pu[x]; // setup an array with cell indices
        y++;
      }
    }
    indices_size=y;
    if (!indices_size) continue;
    y=2;
    result=0;
    //Combo size to check is always one less than the number of indices to combine.
    //while ((!result) && (y<(indices_size-1))) {
    while ((!result) && (y<(indices_size-1)) && (y<(max_size)))
    {
      //printf("Checking column %i for %i-combo's...\n",z,y);
      result += find_combo(indices,indices_size,combo,y,0,0);
      y++;
    }
  }
  //	if (!result) suso_count.missed_combos++;
  return(result);
}

unsigned find_swordfish_2(unsigned int cr[9][9])
{
  unsigned x=0,y=0,z=0,w=0,v=0;
  unsigned mask=0;
  unsigned number=0;
  unsigned found[9];
  unsigned found_i=0; //index
  unsigned result=0;

  //scan rows want 2 or 3 matches
  for (number=1;number<10;number++)
  {
    mask = (1<<number);
    unsigned int arr[9]={0,0,0,0,0,0,0,0,0};
    //setup the array
    //scan columns first
    for (z=0;z<9;z++)
      for (y=0;y<9;y++)
        if (pos_array[cr[z][y]] & mask) arr[z] |= (1<<y);
    //Now we now where number occurs.
    //check the bitcount of the arr array
    found_i=0;
    for (z=0;z<9;z++)
      if (bit_c[arr[z]] == 2 || bit_c[arr[z]] == 3)
      {
        found[found_i++]=z;
      }
    //if bit_c[found_i] > 2 we found at least 3 rows with 2 or 3 possibilities
    //and we need to check if they form a swordfish.
    if (found_i > 2)
    {
      //this screams recursiveness...
      for (z=0;z<(found_i-2);z++)
      {
        for (y=z+1;y<(found_i-1);y++)
        {
          for (x=y+1;x<found_i;x++)
          {
            unsigned test = (arr[found[z]] & arr[found[y]]);
            test |= 				(arr[found[z]] & arr[found[x]]);
            test |= 				(arr[found[y]] & arr[found[x]]);
            if (bit_c[test] == 3)
            {
              // test has 3 common bits. Any uncommon bits ? No swordfish...
              test ^= 0x1FF;
              if ((arr[found[z]] & test) || (arr[found[y]] & test) || (arr[found[x]] & test)) continue;
              //printf("Possible swordfish found for %i : %i %i %i\n",number,found[z],found[y],found[x]);
              //now, call doAND for all the cells in the same columns (whatever)
              test ^= 0x1FF; //flip bits again.
              mask ^= 0x3FE; //flip mask
              for (w=0;w<9;w++)
              {
                //skip rows that make up the swordfish
                if (w==found[z] || w == found[y] || w == found[x]) continue;
                for (v=0;v<9;v++)
                {
                  if (test & (1<<v)) // Right column ?
                    result += doAND(cr[w][v], mask);
                }
              }
              mask ^= 0x3FE; //flip mask again
            }
          }
        }
      }
    }
  }
  return(result);
}

unsigned find_swordfish(void)
{
  unsigned result=0;
  suso_count.total_swordfish++;
  result += find_swordfish_2(rows);
  result += find_swordfish_2(columns);
  if (!result) suso_count.missed_swordfish++;
  return(result);
}

unsigned find_xwing(void)
{
  unsigned x=0,y=0,z=0;
  unsigned number=0;
  unsigned found[9];
  unsigned found_i=0; //index
  unsigned result=0;

  suso_count.total_xwing++;

  for (number=1;number<10;number++)
  {
    found_i=0;
    //printf("Looking at number %i in rows\n",number);
    unsigned mask = (1<<number);
    //run through the rows
    unsigned combo=0; // array to track possible candidates
    for (z=0;z<9;z++)
    {
      unsigned count=0; // counter for occurence of number
      for (y=0;y<9;y++)
      {
        if (pos_array[rows[z][y]] & mask) count++; //number can occur here
      }
      if (count == 2) found[found_i++]=z;
    }
    if (found_i > 1)
    {
      /*			printf("The following rows could be forming an x-wing :");
      			for (y=0;y<found_i;y++) {
      				printf(" %i",found[y]);
      			}
      			printf("\n");*/
      //check
      //found[] contains all rows with 2 occurances of number
      for (z=0;z<(found_i-1);z++)
      {
        for (y=(z+1);y<(found_i);y++)
        {
          if ((found[y]-found[z])<2) continue; // At least 1 column in between
          unsigned yes=0;
          unsigned cols[9];
          for (x=0;x<9;x++)
          {
            unsigned z_cell = rows[found[z]][x];
            unsigned z_val = pos_array[z_cell] & mask;
            if (!z_val) continue;// continue with next x
            unsigned y_cell = rows[found[y]][x];
            unsigned y_val = pos_array[y_cell] & mask;
            if (!y_val) continue;// continue with next x
            cols[yes]=x; //store column
            yes++;
          }
          if (yes==2)
          {
            for (x=0;x<9;x++)
            {
              if (x == found[y] || x == found[z]) continue;
              result+=doAND(rows[x][cols[0]],(mask ^ 0x3FE));
              result+=doAND(rows[x][cols[1]],(mask ^ 0x3FE));
            }
            //printf("Rows %i and %i seem to form an x-wing for %i.\n",found[z],found[y],number);
            // 						//result++;
          }
        }
      }
    }

    found_i=0; // reset array
    // 		printf("Looking at number %i in columns\n",number);
    //run through the columns
    combo=0; // array to track possible candidates
    for (z=0;z<9;z++)
    {
      unsigned count=0; // counter for occurence of number
      for (y=0;y<9;y++)
      {
        if (pos_array[columns[z][y]] & mask) count++; //number can occur here
      }
      if (count == 2) found[found_i++]=z;
    }
    if (found_i > 1)
    {
      /*			printf("The following colums could be forming an x-wing :");
      			for (y=0;y<found_i;y++) {
      				printf(" %i",found[y]);
      			}
      			printf("\n");*/
      //check
      //found[] contains all rows with 2 occurances of number
      for (z=0;z<(found_i-1);z++)
      {
        for (y=(z+1);y<(found_i);y++)
        {
          if ((found[y]-found[z])<2) continue; // At least 1 column in between
          unsigned yes=0;
          unsigned ros[9];
          for (x=0;x<9;x++)
          {
            unsigned z_cell = columns[found[z]][x];
            unsigned z_val = pos_array[z_cell] & mask;
            if (!z_val) continue;// continue with next x
            unsigned y_cell = columns[found[y]][x];
            unsigned y_val = pos_array[y_cell] & mask;
            if (!y_val) continue;// continue with next x
            ros[yes]=x;
            yes++;
          }
          if (yes==2)
          {
            for (x=0;x<9;x++)
            {
              if (x == found[y] || x == found[z]) continue;
              result+=doAND(columns[x][ros[0]],(mask ^ 0x3FE));
              result+=doAND(columns[x][ros[1]],(mask ^ 0x3FE));
            }
            //printf("Columns %i and %i seem to form an x-wing for %i.\n",found[z],found[y],number);
          }
        }
      }
    }
  }
  if (!result) suso_count.missed_xwing++;
  return(result);
}

unsigned search_rows(void)
{
  //Search through each column for values that are limited
  //to a block. If found, filter
  //the other cells in that block.
  unsigned x,y,z,cell,value;
  unsigned result=0;

  //	suso_count.total_check_rows++;

  for (z=0;z<9;z++)
  {
    //check each column
    unsigned pos_blocks[3]={0,0,0};
    for (y=0;y<3;y++)
    {
      for (x=0;x<3;x++)
      {
        cell = rows[z][y*3 + x];
        pos_blocks[y] |= pos_array[cell];
      }
    }
    for (y=0;y<3;y++)
    {
      //This code is unrolled a bit, just to keep it simple.
      //I might turn it around once more later...
      unsigned b1 = pos_array[rows[z][y*3 + 0]];
      unsigned b2 = pos_array[rows[z][y*3 + 1]];
      unsigned b3 = pos_array[rows[z][y*3 + 2]];
      unsigned mask = (b1 & b2) | (b1 & b3) | (b2 & b3);

      mask &= ((pos_blocks[(y+1)%3] | pos_blocks[(y+2)%3] ) ^ 0x3FE );
      if (mask) //there are some bits left...
      {
        //which block are we in ? => z/3 + y
        unsigned block= ((unsigned)(z/3))*3 + y;
        //printf("search_rows : Row(%i) block(%i) -> found %X\n",z,block,mask);
        mask ^= 0x3FE;
        for (x=0;x<3;x++)
        {
          cell = blocks[block][(((z%3)+1)*3)%9 + x]; //fix other rows in block
          result += doAND(cell,mask);
          cell = blocks[block][(((z%3)+2)*3)%9 + x]; //fix other rows in block
          result += doAND(cell,mask);
        }
      }//end if mask
    }//end for y
  }//end for z
  //	if (!result) suso_count.missed_check_rows++;
  return(result);
}

unsigned search_columns(void)
{
  //Search through each column for values that are limited
  //to a block. If found, filter
  //the other cells in that block.
  unsigned x,y,z,cell,value;
  unsigned result=0;

  //	suso_count.total_check_column++;

  for (z=0;z<9;z++)
  {
    //check each column
    unsigned pos_blocks[3]={0,0,0};
    for (y=0;y<3;y++)
    {
      for (x=0;x<3;x++)
      {
        cell = columns[z][y*3 + x];
        pos_blocks[y] |= pos_array[cell];
      }
    }
    for (y=0;y<3;y++)
    {
      //This code is unrolled a bit, just to keep it simple.
      //I might turn it around once more later...
      unsigned b1 = pos_array[columns[z][y*3 + 0]];
      unsigned b2 = pos_array[columns[z][y*3 + 1]];
      unsigned b3 = pos_array[columns[z][y*3 + 2]];
      unsigned mask = (b1 & b2) | (b1 & b3) | (b2 & b3);

      mask &= ((pos_blocks[(y+1)%3] | pos_blocks[(y+2)%3] ) ^ 0x3FE );
      if (mask) //there are some bits left...
      {
        //which block are we in ? => z/3 + y*3
        unsigned block= (unsigned)(z/3) + y*3;
        //printf("search_columns : Column(%i) block(%i) -> found %X\n",z,block,mask);
        mask ^= 0x3FE;
        for (x=0;x<3;x++)
        {
          cell = blocks[block][(z+1)%3 + x*3]; //fix other columns in block
          result += doAND(cell,mask);
          cell = blocks[block][(z+2)%3 + x*3]; //fix other columns in block
          result += doAND(cell,mask);

        }
      }//end if mask
    }//end for y
  }//end for z
  //	if (!result) suso_count.missed_check_column++;
  return(result);
}

unsigned search_blocks(void)
{
  //Search through each block for values that are limited
  //to a column or row within the block. If found, filter
  //the cells in adjacent blocks.
  unsigned x,y,z,cell,value;
  unsigned result=0;

  //	suso_count.total_check_block++;

  for (z=0;z<9;z++)
  {
    //check each block
    unsigned pos_cols[3]={0,0,0};
    unsigned pos_rows[3]={0,0,0};
    unsigned local[9];
    for (y=0;y<9;y++) local[y] = pos_array[blocks[z][y]]; //cache pos_array
    
//     unsigned t1  = (pos_array[blocks[z][0+0]] | (pos_array[blocks[z][3+0]])<<10 | (pos_array[blocks[z][6+0]])<<20) 
//                  | (pos_array[blocks[z][0+1]] | (pos_array[blocks[z][3+1]])<<10 | (pos_array[blocks[z][6+1]])<<20) 
//                  | (pos_array[blocks[z][0+2]] | (pos_array[blocks[z][3+2]])<<10 | (pos_array[blocks[z][6+2]])<<20);
    
    for (y=0;y<3;y++)
    {
      for (x=0;x<3;x++)
      {
        cell = y + x*3;
        pos_cols[y] |= local[cell];
        cell = y*3 + x;
        pos_rows[y] |= local[cell];
      }
    }
    for (y=0;y<3;y++)
    {
      //This code is unrolled a bit, just to keep it simple.
      //I might turn it around once more later...
      unsigned c1 = local[y+0];
      unsigned c2 = local[y+3];
      unsigned c3 = local[y+6];
      unsigned mask = (c1 & c2) | (c1 & c3) | (c2 & c3);

      mask &= ((pos_cols[(y+1)%3] | pos_cols[(y+2)%3] ) ^ 0x3FE );
      if (mask) //there are some bits left...
      {
        // 				printf("search_blocks : Block(%i) column(%i) -> found %X\n",z,y,mask);
        mask ^= 0x3FE;
        unsigned c = y + (z%3)*3; //current column
        for (x=0;x<9;x++)
        {
          if (cell_to_block[columns[c][x]]!=z)
          {
            result += doAND(columns[c][x],mask);
          }
        }
      }//end if mask
    }//end for y
    for (y=0;y<3;y++)
    {
      //This code is unrolled a bit, just to keep it simple.
      //I might turn it around once more later...
      unsigned r1 = local[y*3+0];
      unsigned r2 = local[y*3+1];
      unsigned r3 = local[y*3+2];
      unsigned mask = (r1 & r2) | (r1 & r3) | (r2 & r3);

      mask &= ((pos_rows[(y+1)%3] | pos_rows[(y+2)%3] ) ^ 0x3FE );
      if (mask) //there are some bits left...
      {
        // 				printf("search_blocks : Block(%i) row(%i) -> found %X\n",z,y,mask);
        mask ^= 0x3FE;
        unsigned r = y + (z/3)*3; //current column
        for (x=0;x<9;x++)
        {
          if (cell_to_block[rows[r][x]]!=z)
          {
            result += doAND(rows[r][x],mask);
          }
        }
      }//end if mask
    }//end for y
  }//end for z
  //	if (!result) suso_count.missed_check_block++;
  return(result);
}

unsigned bittify(unsigned *source, unsigned mask)
{
  //this functions turns the elements in source into a packed bitarray.
  //The elements are tested against the mask.
  unsigned target=0;
  unsigned x;

  for (x=0;x<9;x++)
  {
    if (pos_array[*(source +x)] & mask)
    {
      target |= (1<<x);
    }
  }
  return(target);
}
//unsigned find_links(unsigned *source, unsigned indices_size, unsigned combo,unsigned size, unsigned level, unsigned pos)
unsigned find_links(unsigned obj[][9], unsigned *source, unsigned mask, unsigned combo,unsigned size, unsigned level, unsigned pos)
{
  unsigned x,y,z;
  unsigned result=0;

  for (x=pos;x<(9-(size-level-1));x++)
  {
    if (!(*(source + x))) continue;
    combo |= (1<<x); //mark...
    if (level == (size-1))
    {
      //created an n-combo....
      unsigned test=0;
      for (y=0;y<9;y++)
      {
        if (combo & (1<<y)) test |= *(source+y);
      }
      if (bit_c[test] == size)
      {
        //we may have found something...
        for (y=0;y<9;y++)
        {
          if (test & (1 << y))
          { //this column needs to be filtered
            for (z=0;z<9;z++)
            {
              if (combo & (1<<z)) continue; //skip this row
              if (pos_array[obj[y][z]])
              { //unsolved cells only
                result+=doAND(obj[y][z],mask);
              }
            }
          }
        }
      }
    }
    else
    {
      result += find_links(obj,source,mask,combo,size,level+1,x+1);
    }
    combo ^= (1<<x); //unmark...
  }
  return(result);
}

unsigned find_n_links(unsigned max_n)
{
  //it seems to be useless to call this function with a value larger than 3
  //With max_n=4 it does solve two additional puzzles, but that is due to
  //the fact that multicolouring isn't working 100% yet...
  unsigned x=0,y=0,number=0;;
  unsigned arr[9];
  unsigned result=0;

  for (number=1;number<10;number++)
  {
    //rows first
    unsigned mask = (1<<number);
    for (x=0;x<9;x++)
    {
      arr[x]=bittify(rows[x],mask);
    }
    //now we only need to find n rows with n matching possibilities.
    // 2 = x-wing, 3 = swordfish...
    for (y=2;y<=max_n;y++)
    {
      result += find_links(columns,arr,mask ^ 0x3FE,0,y,0,0);
    }
    for (x=0;x<9;x++)
    {
      arr[x]=bittify(columns[x],mask);
    }
    //now we only need to find n rows with n matching possibilities.
    // 2 = x-wing, 3 = swordfish...
    for (y=2;y<=max_n;y++)
    {
      result += find_links(rows,arr,mask ^ 0x3FE,0,y,0,0);
    }
  }
  return(result);
}

unsigned naked_single(void)
{
  //checks for each cell if it has been left
  //with just one possibility
  //IE : only one bit set, but no value yet.

  unsigned x=0;
  unsigned mask=0;
  unsigned z=0;
  unsigned found=0;
  unsigned result=0;

  //	suso_count.total_naked_single++;

  do
  {
    found=0;
    for (x=0;x<81;x++)
    {
      mask=pos_array[x];
      if (bit_c[mask] == 1) // only one possibility left
      {
        z = b2n(mask);
        setcell(x,z);
        found=1;
        //result++;
        break; //leave the for x loop, restart.
      }
    }
  }
  while (found);
  //	if (!result) suso_count.missed_naked_single++;
  return(result);
}

unsigned doAND(unsigned cell, unsigned mask)
{
  unsigned result=0;
  unsigned val_pos = pos_array[cell];

  //	suso_count.total_doAND++;
  val_pos &= mask; //and the possibilities value

  //	if (val_pos != pos_array[cell]) {// changed ?
  result=(val_pos != pos_array[cell]);
  pos_array[cell] = val_pos;
  //	} //else suso_count.missed_doAND++;
  return(result);
}

unsigned setcell(unsigned cell, unsigned value)
{
  unsigned x=0;
  unsigned mask=0;
  unsigned block=0;
  unsigned row=0;
  unsigned column=0;
  unsigned result=0;

  cells_array[cell] = value;
  cells_left--;

  mask=(1<<value);
  mask^=0x3FE; // invert mask.

  block = cell_to_block[cell];
  row = cell_to_row[cell];
  column = cell_to_column[cell];

  for (x=0;x<9;x++)
  {
    //		if (!cells_array[blocks[block][x]]) result += doAND(blocks[block][x],mask);
    //		if (!cells_array[rows[row][x]]) result += doAND(rows[row][x],mask);
    //		if (!cells_array[columns[column][x]]) result += doAND(columns[column][x],mask);
    doAND(blocks[block][x],mask);
    doAND(rows[row][x],mask);
    doAND(columns[column][x],mask);
  }
  //pos_array[cell]=(1<<value);
  pos_array[cell]=0;
  return(1);
}

// unsigned hidden_single3(unsigned int *obj) //original, getting up to 7400 puz/GHz/sec
// {
//   unsigned y,value; //iterators 'n stuff.
//   unsigned bc=0;
//   unsigned result=0;
//   
//   unsigned short __attribute__ ((aligned (16))) r[96];
//   unsigned short __attribute__ ((aligned (16))) s[16];
// 
//   for (y=0;y<9;y++) {
//     r[y]=r[y+9]=r[y+18]=r[y+27]=r[y+36]=r[y+45]=r[y+54]=r[y+63]=(short)pos_array[*(obj+y)];
//   }
// 
//   s[8]=r[8];
//   
//   __m128i m0,m1,m2;
//   
//   _mm_empty();
//   m0 = _mm_load_si128((__m128i *)r);
//   for (y=1;y<9;y++) {
//     m1 = _mm_load_si128((__m128i *)&r[y*8]);
//     m0 = _mm_andnot_si128(m1,m0);
//     s[8] &= ~r[y-1];
//   }
//   _mm_store_si128((__m128i *)s,m0);
// 
//   for (y=0;y<9;y++)
//   {
//     value = bit_c_s[s[y]];
//     if (value) //single solution found
//     {
//       result++;
//       result += setcell(*(obj + y),value);
//     }
//   } // end for y
//   
//   //printf("Debug : Leaving single3\n");
//   
//   return(result);
// }

unsigned hidden_single2(unsigned int *obj) //original, getting up to 7400 puz/GHz/sec (P4@3.2GHz, 12250 on a Dual Core @ 2.13GHz)
{
  unsigned y,z,mask,cell,value; //iterators 'n stuff.
  unsigned bc=0;
  unsigned result=0;

  unsigned int r[9];
  unsigned int s[9];

  for (y=0;y<9;y++) {
    s[y]=r[y]=pos_array[*(obj+y)];
  }

  s[0] &= ~(r[1] | r[2] | r[3] | r[4] | r[5] | r[6] | r[7] | r[8]);
  s[1] &= ~(r[0] | r[2] | r[3] | r[4] | r[5] | r[6] | r[7] | r[8]);
  s[2] &= ~(r[1] | r[0] | r[3] | r[4] | r[5] | r[6] | r[7] | r[8]);
  s[3] &= ~(r[1] | r[2] | r[0] | r[4] | r[5] | r[6] | r[7] | r[8]);
  s[4] &= ~(r[1] | r[2] | r[3] | r[0] | r[5] | r[6] | r[7] | r[8]);
  s[5] &= ~(r[1] | r[2] | r[3] | r[4] | r[0] | r[6] | r[7] | r[8]);
  s[6] &= ~(r[1] | r[2] | r[3] | r[4] | r[5] | r[0] | r[7] | r[8]);
  s[7] &= ~(r[1] | r[2] | r[3] | r[4] | r[5] | r[6] | r[0] | r[8]);
  s[8] &= ~(r[1] | r[2] | r[3] | r[4] | r[5] | r[6] | r[7] | r[0]);

  for (y=0;y<9;y++)
  {
    value = bit_c_s[s[y]];
    if (value) //single solution found
    {
      result++;
      result += setcell(*(obj + y),value);
    }
  } // end for y
  return(result);
}

unsigned hidden_single1(unsigned int *obj) //original, getting up to 7400 puz/GHz/sec, 12250 on a Dual Core :)
{
  unsigned x,y,z,mask,cell,value; //iterators 'n stuff.
  unsigned bc=0;
  unsigned result=0;

  unsigned int r[9];
  //unsigned int s[9];

  for (y=0;y<9;y++) {
    r[y]=pos_array[*(obj+y)];
  }

  for (x=1;x<10;x++) {
    unsigned count=0;
    unsigned found;
    unsigned mask = 1<<x;
    //check each bit
    for (y=0;y<9;y++) {
      if (r[y] & mask) {
        count++;
        found=y;
      }
    }
    if (count == 1) {
      //do something
      result++;
      result += setcell(*(obj + found),value);
    }
  }
  
  return(result);
}

unsigned hidden_single(void)
{
  //check each cell if it is left with just one possibility
  // due to the cells in the rest of the block/col/row
  unsigned x; //iterators 'n stuff.
  unsigned result=0;

  //	suso_count.total_hidden_single++;

  int found = 0;
  //lets do rows first.
  //for some reason, 3 separate loops is faster
  //than just one loop for all three. It must be memory/cache related...
  for (x=0;x<9;x++)
  {
    result+=hidden_single2(rows[x]);
  }
  for (x=0;x<9;x++)
  {
    result+=hidden_single2(columns[x]);
  }
  for (x=0;x<9;x++)
  {
    result+=hidden_single2(blocks[x]);
  }
  return(result);
}

void write_puzzle(FILE *F)
{
  unsigned x=0;
  char p[100];
  for (x=0;x<81;x++)
  {
    p[x]=(cells_array[x]+0x30);
  }
  p[81]=0xA; // endl
  p[82]=0;
  fputs(p,F);
}

unsigned set_puzzle(char *s)
{
  unsigned x = 0;
  unsigned c = 0;
  unsigned unsolved = 81;

  cells_left=81;

  for (x=0;x<81;x++)
  {
    c = *(puz+x);
    if ((c < 0x30) || (c > 0x39))
    {
      // error !!!
      return(666);
    }
    c -= 0x30; // correct ascii val (0x30 = '0')
    puzzle[x] = c;
    if (c) unsolved--;
  }
}

unsigned bitcount(unsigned int w)
{
  return bit_c[w];
}

void init_lookup(void)
{
  //unsigned int cell_to_block[81];
  //unsigned int cell_to_row[81];
  //unsigned int cell_to_column[81];
  unsigned int x=0,y=0,z=0,c=0;
  unsigned yrange=0;
  unsigned xrange=0;

  //init lookup arrays
  for (x=0;x<81;x++)
  {
    cell_to_row[x]=getrow(x);
    cell_to_column[x]=getcolumn(x);
    cell_to_block[x]=getblock(x);
    rows[getrow(x)][getcolumn(x)] = x;
    columns[getcolumn(x)][getrow(x)] = x;
  }
  for (z=0;z<9;z++)
  {
    yrange = (int3(z) % 3) * 3;
    xrange = (mod3(z) * 3);
    c=0;
    for (y=yrange;y<(yrange+3);y++)
    {
      for (x=xrange;x<(xrange+3);x++)
      {
        blocks[z][c]=x+y*9;
        c++;
      }
    }
  }

  //init bitcount array
  for (x=0;x<0x3FE;x++)
  {
    bit_c[x]=old_bitcount(x);
    if (bit_c[x]==1) {
      bit_c_s[x]=b2n(x);
    }
  }
//init masktable.
//  masktable[0x0]=0x0; masktable[0x1]=0x2;
//  masktable[0x2]=0x8;	masktable[0x3]=0xA;
//  masktable[0x4]=0x20;	masktable[0x5]=0x22;
//  masktable[0x6]=0x28;	masktable[0x7]=0x2A;
//  masktable[0x8]=0x80;	masktable[0x9]=0x82;
//  masktable[0xA]=0x88;	masktable[0xB]=0x8A;
//  masktable[0xC]=0xA0;	masktable[0xD]=0xA2;
//  masktable[0xE]=0xA8;	masktable[0xF]=0xAA;
//  for (x=16;x<1024;x++) {
//    unsigned x1 = x       & 0xF;
//    unsigned x2 = (x>>4)  & 0xF;
//    unsigned x3 = (x>>8)  & 0xF;
//    masktable[x] = masktable[x1] | masktable[x2]<<8 | masktable[x3]<<16;
//  }
}

unsigned old_bitcount(unsigned int w)
{
  //stolen from the web. It does look nice, doesn't it ?
  w = (0x55555555 & w) + (0x55555555 & (w>> 1));
  w = (0x33333333 & w) + (0x33333333 & (w>> 2));
  w = (0x0f0f0f0f & w) + (0x0f0f0f0f & (w>> 4));
  w = (0x00ff00ff & w) + (0x00ff00ff & (w>> 8));
  w = (0x0000ffff & w) + (0x0000ffff & (w>>16));
  return (w);
}

void init_arrays(void)
{
  unsigned x=0;
  unsigned y=0;
  unsigned z=0;
  unsigned c=0;

  for (x=0;x<81;x++)
  {
    pos_array[x]=0x3FE; // 9 bits set, yes, it's one off...
    cells_array[x]=0;
  }
  //set puzzle.

  for (x=0;x<81;x++)
  {
    if (puzzle[x]) // not zero
    {
      setcell(x,puzzle[x]);
    }
  }
}

unsigned b2n (unsigned mask)
{
  //returns the order of the first set bit in mask
  //calculate number
  //!!!! this function is 1-based !!!!
  //!!!! only used for the pos_array !!!!
  //!!!! BEWARE, exit condition is NOT CHECKED !!!!
  unsigned c=0;
  for (c=1;c<9;c++)
  {
    if (mask == (1<<c))
    {
      break;
    }
  }
  return(c);
}

void dumpstate(void)
{
  unsigned x,y,z;
  printf("Current state of the cells :\n");
  for (x=0;x<81;x++) printf("%i",cells_array[x]);
  printf("\n ");
  for (x=0;x<81;x++)
  {
    printf("%i ",cells_array[x]);
    if (((x+1) % 27) == 0)
      printf("\n");
    if (((x+1) % 9) == 0)
      printf("\n");
    if (((x+1) % 3) == 0)
      printf(" ");
  }
  printf("State of the possibility matrix:\n");
  for (y=0;y<9;y++)
  {
    printf("-------------------------------------------------------------------------------------------\n");
    for (x=0;x<9;x++)
    {
      printf("|");
      for (z=1;z<10;z++)
      {
        if (pos_array[rows[y][x]] & (1<<z))
        {
          printf("%i",z);
        }
        else
        {
          printf(" ");
        }
      }
    }
    printf("|\n");
    printf("-------------------------------------------------------------------------------------------\n");
    if (((y+1) % 3) == 0) printf("\n");
  }
  printf("Cells left to solve : %i\n",cells_left);
}

// TODO : Per function, track changes since last call.
// 				After a function has been executed, and it is called again, check if
//				any function before that actually changed anything. If not, skip executing the function.
//				NOTE: I feel this does make sense somehow, but I'm afraid it doesn't actually help.
//							This means that all functions should finish completely, and not exit prematurely, which they do now.
