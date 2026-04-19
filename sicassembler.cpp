#include<bits/stdc++.h>
using namespace std;
//ntou01257127
//constants
//remember to change file paths when testing
//string input_file = "C:\\Users\\林哲緯\\Desktop\\assembler\\input.txt";
//string output_file = "C:\\Users\\林哲緯\\Desktop\\assembler\\output.txt";
string input_file = "../input.txt"; //relative to output folder where the exe file is
string output_file = "../output.txt";
map<string,int> Optab = {
    {"ADD",0x18}, {"AND",  0x40},{"COMP", 0x28},{"DIV",  0x24},
    {"J",    0x3C},{"JEQ",  0x30},{"JGT",  0x34},{"JLT",  0x38},
    {"JSUB", 0x48},{"LDA",  0x00},{"LDCH", 0x50},{"LDL",  0x08},
    {"LDX",  0x04},{"MUL",  0x20},{"OR",   0x44},{"RD",   0xD8},
    {"RSUB", 0x4C},{"STA",  0x0C},{"STCH", 0x54},{"STL",  0x14},
    {"STSW", 0xE8},{"STX",  0x10},{"SUB",  0x1C},{"TD",   0xE0},
    {"TIX",  0x2C},{"WD",   0xDC}
};
vector<string> directives = {"START", "END", "BYTE", "WORD", "RESB", "RESW"};
//assembler variables
map<string,int> symbol_table;
int program_length = 0;
string cmd[3] = {"", "", ""}; //for parsing input line into label, opcode, operand

void parser(stringstream& line_ss){
    string label, opcode, operand;
    line_ss >> label >> opcode >> operand;
    if(operand == "" || operand[0]=='.'){
        if(opcode == ""|| opcode[0]=='.'){
            cmd[0] = "";
            cmd[1] = label;
            cmd[2] = ""; 
        }else{
            cmd[0] = "";
            cmd[1] = label;
            cmd[2] = opcode;
        }
    }else if(label[0] == '.' || label[0] == '\n'){
        //comment line, skip
        cmd[0] = cmd[1] = cmd[2] = ""; //reset cmd
    }else{
        cmd[0] = label;
        cmd[1] = opcode;
        cmd[2] = operand;
    }
}
void pass1(ifstream& instructions){
    int locctr = 0; //location counter
    string line;
    for(getline(instructions,line);; getline(instructions,line)){
        stringstream line_ss(line);
        parser(line_ss);
        if(cmd[0] == "" && cmd[1]== "" && cmd[2] == ""){
            continue;
        }
        if(cmd[1] == "START"){
            locctr = stoi(cmd[2], nullptr, 16); //convert hex to decimal
        }else if(cmd[1] == "END"){
            program_length = locctr; //will be used to write header
            break;
        }
        if(cmd[0] != ""){
            if(symbol_table.find(cmd[0]) != symbol_table.end()){
                cerr << "Error: Duplicate symbol " << cmd[0] << endl;
                continue;
            }
            symbol_table[cmd[0]] = locctr;
        }
        
        if(Optab.find(cmd[1]) != Optab.end() || cmd[1] == "WORD"){
            locctr += 3; //all instructions are 3 bytes
        }else if(cmd[1] == "RESW"){
            locctr += 3 * stoi(cmd[2]); //reserve words
        }else if(cmd[1] == "RESB"){
            locctr += stoi(cmd[2]); //reserve bytes
        }else if(cmd[1] == "BYTE"){
            if(cmd[2][0]=='C'){
                locctr += cmd[2].length() - 3; //subtract C'' and count characters
            }else if(cmd[2][0]=='X'){
                locctr += (cmd[2].length() - 3) / 2; //subtract X'' and count nibbles
            }
        }

        if(instructions.eof()){
            cerr << "Error: Missing END directive!" << endl;
            break;
        }
    }
    return;
}
void write_text_record(ofstream& outfile, string& current_text_record, int& record_start_addr){
    if(current_text_record != ""){
        int record_length = current_text_record.length() / 2; //each byte is 2 hex chars
        outfile << "T" << setw(6) << setfill('0') << hex << record_start_addr
                << setw(2) << setfill('0') << hex << record_length
                <<current_text_record << endl;
        //current txt record will be whatever is left after writing out the full record, which could be the start of the next record
        current_text_record = "";
    }
}
//build object code in pass 2
void pass2(ifstream& instructions){
    ofstream outfile(output_file);
    //write header record
    int starting = 0;
    int locctr = 0; //location counter
    int linestart = 0; //starting address of current text record
    //switch T line every 30 bytes or when reserving space
    string current_text_record = "";
    string line;
    string label,opcode,operand;
    for(getline(instructions,line);; getline(instructions,line)){
        stringstream line_ss(line);
        parser(line_ss);
        if(cmd[0] == "" && cmd[1]== "" && cmd[2] == "") continue;
        if(cmd[1] == "START"){
            locctr = stoi(cmd[2], nullptr, 16); //convert hex to decimal
            starting = locctr;
            linestart = locctr;
            outfile <<"H"<<left<<setw(6)<<setfill(' ')<<cmd[0]
                    <<right<<setw(6)<<setfill('0')<<hex<<uppercase<<starting
                    <<right<<setw(6)<<setfill('0')<<hex<<uppercase<<program_length - starting<<endl;
            continue;
        }else if(cmd[1] == "END"){
            //print leftover
            write_text_record(outfile, current_text_record, linestart);
            outfile << "E" << setw(6) << setfill('0') << hex << starting << endl;
            break;
        }
        
        if(Optab.find(cmd[1]) != Optab.end()){
            int opcode = Optab[cmd[1]];
            int operand_addr = 0;
            if(cmd[2] != ""){
                if(symbol_table.find(cmd[2]) != symbol_table.end()){
                    operand_addr = symbol_table[cmd[2]];
                }else if(cmd[2].substr(cmd[2].length() - 2) == ",X"){ //check for indexed addressing
                    string symbol = cmd[2].substr(0, cmd[2].length() - 2);
                    if(symbol_table.find(symbol) != symbol_table.end()){
                        operand_addr = symbol_table[symbol] + 0x8000; //set x bit for indexed addressing
                    }
                }else{
                    cerr << "Error: Undefined symbol " << cmd[2] << endl;
                }
            }
            stringstream object_code_ss;
            object_code_ss << hex << uppercase << setfill('0') << setw(2) << opcode
                           << setfill('0') << setw(4) << operand_addr;
            if(locctr + 3 - linestart > 30){ //write text record if it reaches 30 bytes
                write_text_record(outfile, current_text_record, linestart);
                linestart = locctr - (current_text_record.length() / 2); //update starting address for next text record, which is current locctr minus the bytes that are still in the current text record
            }
            current_text_record += object_code_ss.str();
            locctr += 3;
        }else if(cmd[1] == "WORD"){
            int value = stoi(cmd[2]); 
            string object_code = "";
            stringstream object_code_ss;
            object_code_ss << hex << uppercase << setfill('0') << setw(6)<< value;
            
            
            if(locctr + 3 - linestart > 30){ //write text record if it reaches 30 bytes
                write_text_record(outfile, current_text_record, linestart);
                linestart = locctr;
            }
            current_text_record += object_code_ss.str();
            locctr += 3; //WORD is always 3 bytes
        }else if(cmd[1] == "BYTE"){
            vector<int> byte_values;
            char type = cmd[2][0];
            string object_code = "";
            string code = cmd[2].substr(2, cmd[2].length() - 3); //extract content inside C'' or X''
            if(type=='C'){
                stringstream object_code_ss;
                for(char c : code){
                    byte_values.push_back((int)c); //convert each character to its ASCII value and add to vector
                }
                for(int val : byte_values){
                    object_code_ss << hex << uppercase << setfill('0') << setw(2) << val; //convert each byte value to 2-digit hex and concatenate
                }
                object_code = object_code_ss.str();
            }else if(type=='X'){
                object_code = code; //for hex, the content is already the object code
            }
            
            if(locctr + object_code.length() / 2 - linestart > 30){ //write text record if it reaches 30 bytes
                write_text_record(outfile, current_text_record, linestart);
                linestart = locctr;
            }
            locctr += object_code.length() / 2; //each byte is 2 hex chars
            current_text_record += object_code;
        }else if(cmd[1] == "RESW"){
            write_text_record(outfile, current_text_record, linestart); //write out any pending text record before reserving space
            locctr += 3 * stoi(cmd[2]); //reserve words, no object code
            linestart = locctr; //update starting address for next text record since we can't have text records spanning reserved space
        }else if(cmd[1] == "RESB"){
            write_text_record(outfile, current_text_record, linestart); //write out any pending text record before reserving space
            locctr += stoi(cmd[2]); //reserve bytes, no object code
            linestart = locctr; //update starting address for next text record since we can't have text records spanning reserved space
        }

        if(instructions.eof()){
            cerr << "Error: Missing END directive!" << endl;
            break;
        }
    }
    outfile.close();
}
    
int main(){
    ifstream infile(input_file);
    if(!infile.is_open()){
        cerr << "Error: cannot open file!" << endl;
        return 1;
    }
    pass1(infile);
    infile.clear();
    infile.seekg(0);
    cout<< '\n'<<"Symbol Table:" << endl;
    for(auto& sym : symbol_table){
        cout << sym.first << " " << hex << sym.second << endl;
    } 
    pass2(infile);
    infile.close();
}