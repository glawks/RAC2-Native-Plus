// SPDX-License-Identifier: GPL-3.0-only
// Copyright (c) 2026 glawks
// The PAL languages: letter bytes, conversions and the translation table.
#include "../src/words.hpp"
#include <cassert>
#include <cstring>
#include <iostream>
#include <set>
int main(){
    using namespace words;
    // Every letter goes to UTF-8 and back, and changes case in both ways.
    for(unsigned c=first_letter;c<first_letter+letter_count;++c){
        if(!accented(static_cast<unsigned char>(c)))continue;
        const std::string byte(1,char(c)),text=to_utf8(byte);
        bool complete=false;
        assert(text.size()==2&&from_utf8(text,&complete)==byte&&complete);
        assert(lower(upper(byte))==lower(byte));
    }
    assert(from_utf8("\xC3\xA9")=="\x8C"&&from_utf8("\xC3\x9C")=="\xA3"&&from_utf8("\xC3\xB1")=="\xA9"&&from_utf8("\xC3\x9F")=="\xAC");
    assert(!accented(0xAD)&&!accented(0xB0)&&!accented(0x7F)&&base_letter(0x8C)=='e'&&base_letter(0xA3)=='U');
    // UTF-8 stays as it is, a limit never cuts a letter, and what the game has
    // no letter for is reported.
    assert(to_utf8("\xC3\xA9")=="\xC3\xA9"&&to_utf8("a\x8C",2)=="a");
    bool complete=true;assert(from_utf8("\xE6\x97\xA5",&complete)=="?"&&!complete);
    assert(from_utf8("\xFF",&complete)=="?"&&!complete);
    assert(from_utf8("a\xE2\x80\x99s")=="a's");
    // The table: no English twice, no empty word, only letters the game has.
    std::set<std::string> seen;
    for(const auto& e:table){
        assert(seen.insert(e.english).second);
        for(const char* word:e.other){assert(*word);const auto ours=from_utf8(word,&complete);assert(complete&&to_utf8(ours)==word);}
    }
    assert(translations(0).empty()&&translations(english).empty()&&translations(6).empty());
    for(int language=french;language<=italian;++language)assert(translations(language).size()==std::size(table));
    const auto german_words=translations(german);
    assert(say(&german_words,"Exit")=="Beenden"&&say(&german_words,"Some mod")=="Some mod"&&say(nullptr,"Exit")=="Exit");
    std::cout<<"Words tests passed: "<<std::size(table)<<" texts\n";
}
