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

#include <stdio.h>

//declarations
void dumpstate(void);
unsigned bitcount(unsigned);
unsigned doAND(unsigned, unsigned mask);
void init_arrays(void);
unsigned setcell(unsigned, unsigned);
unsigned naked_single(void);
unsigned hidden_single();
unsigned b2n (unsigned mask); //map bit to number, used for pos_array
unsigned search_blocks(void);
unsigned set_puzzle(char *s);
void write_puzzle(FILE *F);
unsigned find_combos(unsigned);
unsigned find_combo(unsigned *indices, unsigned indices_size, unsigned combo,unsigned size, unsigned level, unsigned pos);
unsigned search_columns(void);
unsigned search_rows(void);
void init_lookup(void);
unsigned old_bitcount(unsigned);
unsigned coloring(void);
unsigned xy_wing(void);
unsigned find_n_links(unsigned max_n);
unsigned find_single(void);
unsigned find_swordfish(void);
unsigned find_xwing(void);
//#define DEBUG

struct counters {
	unsigned total_doAND;
	unsigned missed_doAND;
	unsigned found_doAND;
	unsigned total_hidden_single;
	unsigned missed_hidden_single;
	unsigned total_check_rows;
	unsigned missed_check_rows;
	unsigned total_check_column;
	unsigned missed_check_column;
	unsigned total_check_block;
	unsigned missed_check_block;
	unsigned total_naked_single;
	unsigned missed_naked_single;
	unsigned total_xwing;
	unsigned missed_xwing;
	unsigned total_swordfish;
	unsigned missed_swordfish;
	unsigned total_coloring;
	unsigned missed_coloring;
	unsigned total_combos;
	unsigned missed_combos;
};

