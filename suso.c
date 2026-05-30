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


#ifdef HAVE_CONFIG_H
#include <config.h>
#endif

#include <stdio.h>
#include <stdlib.h>
#include <time.h>

#include "functions.h"


//external defs
extern unsigned puzzle[];
extern int cells_left;
extern struct counters suso_count;

extern char puz[];

void do_logic(void)
{
  unsigned test=1;
  while (test)
  {
    while (test)
    {
      while (test)
      {
        while (test)
        {
          while (test)
          {
            while (test)
            {
              while (test)
              {
                while (test)
                {
                  while (test)
                  {
                    while (test)
                    {
                      while (test)
                      {
                        test=0;
                        if (cells_left) test = naked_single();
                      }
                      if (cells_left) test = hidden_single();
                    }
                    if (cells_left) test = search_columns();
                  }
                  if (cells_left) test = search_rows();
                }
                if (cells_left) test = search_blocks();
              }
              if (cells_left) test = find_combos(8);
            }
            if (cells_left) test = find_xwing();
          }
          if (cells_left) test = find_swordfish();
        }
        if (cells_left) test = coloring();
      }
      if (cells_left) test = xy_wing();
    }
    //if (cells_left) test = find_n_links(4);
  }
}

int main(int argc, char *argv[])
{
  unsigned p_count=0;
  unsigned p_failed=0;

  double total_time=0.0;

//  strcpy(puz, "000005803007003150000060007600380070900000008030079006500030000089600200304200000");
  init_lookup(); //set bitcount array
  FILE *IFP, *OFP;

// STRESS TESTING. LOOPING THROUGH THE UNSOLVED LIST
 int stress;
 for (stress=0;stress<10;stress++) {
  //IFP = fopen("sudoku17.txt","r");
  //OFP = fopen("sol17.txt","w");
  IFP = fopen("sol17.txt","r");
  while (fgets(puz,99,IFP) != NULL)
  {
    //after reading a line, remove the \n
    puz[81]=0;
    p_count++;
    set_puzzle(puz);
    init_arrays();
    //		printf("Solving puzzle %i \n",p_count);
    clock_t start = clock();
    do_logic();
    clock_t end = clock();
    total_time +=  (float)(end-start) / CLOCKS_PER_SEC;
    if (cells_left>0)
    {
      printf("Solving puzzle %i : ",p_count);
      printf("%i cells left -> Failed !\n",cells_left);
      p_failed++;
      //write_puzzle(OFP);
    }
  }

  fclose(IFP);
 }
// STRESS TESTING. LOOPING THROUGH THE UNSOLVED LIST
  //fclose(OFP);
  printf("No of puzzles : %i, solved %i, failed %i, %02.2f %% solved\n",p_count,(p_count-p_failed),p_failed,(p_count-p_failed)*100.0/p_count);
  /*	printf("Suso_count.total_doAND = \t\t%i\n",suso_count.total_doAND);
  	printf("Suso_count.missed_doAND = \t\t%i\n",suso_count.missed_doAND);
  	printf("Percentage : \t\t\t\t\t%02.02f\n", (suso_count.missed_doAND*100.0/suso_count.total_doAND));
  	printf("Suso_count.found_doAND = \t\t%i\n\n",suso_count.found_doAND);
  	printf("Suso_count.total_naked_single = \t%i\n", suso_count.total_naked_single );
  	printf("Suso_count.missed_naked_single = \t%i\n", suso_count.missed_naked_single );
  	printf("Percentage : \t\t\t\t\t%02.02f\n", (suso_count.missed_naked_single*100.0/suso_count.total_naked_single));
  	printf("Suso_count.total_hidden_single = \t%i\n", suso_count.total_hidden_single );
  	printf("Suso_count.missed_hidden_single = \t%i\n", suso_count.missed_hidden_single );
  	printf("Percentage : \t\t\t\t\t%02.02f\n", (suso_count.missed_hidden_single*100.0/suso_count.total_hidden_single));
  	printf("Suso_count.total_check_rows = \t\t%i\n", suso_count.total_check_rows );
  	printf("Suso_count.missed_check_rows = \t\t%i\n", suso_count.missed_check_rows );
  	printf("Percentage : \t\t\t\t\t%02.02f\n", (suso_count.missed_check_rows*100.0/suso_count.total_check_rows));
  	printf("Suso_count.total_check_column = \t%i\n", suso_count.total_check_column );
  	printf("Suso_count.missed_check_column = \t%i\n", suso_count.missed_check_column );
  	printf("Percentage : \t\t\t\t\t%02.02f\n", (suso_count.missed_check_column*100.0/suso_count.total_check_column));
  	printf("Suso_count.total_check_block = \t\t%i\n", suso_count.total_check_block );
  	printf("Suso_count.missed_check_block = \t%i\n", suso_count.missed_check_block );
  	printf("Percentage : \t\t\t\t\t%02.02f\n", (suso_count.missed_check_block*100.0/suso_count.total_check_block));
  	printf("Suso_count.total_xwing = \t\t%i\n", suso_count.total_xwing );
  	printf("Suso_count.missed_xwing = \t\t%i\n", suso_count.missed_xwing );
  	printf("Percentage : \t\t\t\t\t%02.02f\n", (suso_count.missed_xwing*100.0/suso_count.total_xwing));
  	printf("Suso_count.total_swordfish = \t\t%i\n", suso_count.total_swordfish );
  	printf("Suso_count.missed_swordfish = \t\t%i\n", suso_count.missed_swordfish );
  	printf("Percentage : \t\t\t\t\t%02.02f\n", (suso_count.missed_swordfish*100.0/suso_count.total_swordfish));
  	printf("Suso_count.total_coloring = \t\t%i\n", suso_count.total_coloring );
  	printf("Suso_count.missed_coloring = \t\t%i\n", suso_count.missed_coloring );
  	printf("Percentage : \t\t\t\t\t%02.02f\n", (suso_count.missed_coloring*100.0/suso_count.total_coloring));
  	printf("Suso_count.total_combos = \t\t%i\n", suso_count.total_combos );
  	printf("Suso_count.missed_combos = \t\t%i\n", suso_count.missed_combos );
  	printf("Percentage : \t\t\t\t\t%02.02f\n", (suso_count.missed_combos*100.0/suso_count.total_combos));*/
  printf("Total time spent inside do_logic : %f\n",total_time);
  printf("Avarage time spent per puzzle : %f msecs\n",(total_time*1000)/p_count);
  printf("Average number of puzzles per second per GHz : %f\n",((p_count/total_time)/3.2));
  return EXIT_SUCCESS;
}

