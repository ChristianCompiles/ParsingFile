#include <fstream>
#include <random>
#include <string>
#include <vector>
#include <iostream>

void create_test_file(const long int num_bytes)
{

    std::ofstream outFile("output.txt");
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_int_distribution<int> dist(65, 90);

   

    // 3. Generate the random integer
    int random_num = dist(gen);

    for (int i{0}; i < num_bytes; ++i)
    {
         const char ch = static_cast<unsigned char> (dist(gen));
        //std::cout << ch << std::endl;

        outFile.put(ch);
        outFile.put(' ');
    }
    outFile.put('\n');
    outFile.close();
    

}

void display_map(const std::vector<int> &map)
{
    for(int i = 0; i < map.size(); ++i)
    {
        std::cout << (static_cast <unsigned char> (i+65)) << ": " << map.at(i) << std::endl;
    }
}

void slow_parse(const std::string file_name, std::vector<int>& map)
{
    
    std::ifstream is(file_name);
    if (!is)
    {
        std::cerr << "Could not open " << file_name << '\n';   
    }
        char ch;
        while (is.get(ch))
        {
            if (std::isspace(static_cast<unsigned char>(ch)))
                continue; 

            int ch_as_int = static_cast<int> (ch);
            
            std::cout << ch << std::endl;
            int index =  ch_as_int - 65;
            if (index > ((90-65)+1))
                std::cout << "ERROR: " << index << std::endl;
            map.at(index)++;
        }
    }
        
    
    

int main()
{
    std::vector<int> map((90-65)+1);

    //create_test_file(100'000);
    slow_parse("output.txt", map);
    display_map(map);
    return 0;

}