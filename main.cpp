#include <fstream>
#include <random>
#include <string>
#include <vector>
#include <iostream>
#include <chrono>
#include <thread>
#include <filesystem>
#include <ranges>
#include <sys/mman.h>
#include <fcntl.h>
#include <err.h>

void create_test_file(const long int num_bytes)
{
    std::ofstream outFile("output.txt");
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_int_distribution<int> dist(65, 90);

    // 3. Generate the random integer
    int random_num = dist(gen);

    for (int i{0}; i < num_bytes/2; ++i)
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

void naive_parse(const std::string file_name, std::vector<int>& map)
{
    
    std::ifstream is(file_name);
    if (!is)
    {
        std::cerr << "Could not open " << file_name << '\n';  
        return; 
    }
        char ch;
        while (is.get(ch))
        {
            if (std::isspace(static_cast<unsigned char>(ch)))
                continue; 

            int ch_as_int = static_cast<int> (ch);
            
            //std::cout << ch << std::endl;
            int index =  ch_as_int - 65;
            if (index > ((90-65)+1))
                std::cout << "ERROR: " << index << std::endl;
            map.at(index)++;
        }
}


void mmap_sub_parse(char* addr, std::vector<int> &map, const int pos, const int length_of_section)
{

    char* start = addr + pos;

    char ch;

    for (int i{0}; i < length_of_section; ++i){

        ch = *(start+i);

        if (std::isspace(static_cast<unsigned char>(ch)))
                continue; 

        int ch_as_int = static_cast<int> (ch);
        
        //std::cout << ch << std::endl;
        int index =  ch_as_int - 65;
        //std::cout << "index: " << index << std::endl;
        if (index > ((90-65)+1))
            std::cout << "ERROR: " << index << std::endl;
        map.at(index)++;
    }
}

void sub_parse(const std::string file_name, std::vector<int> &map, const int pos, const int length_of_section)
{
    std::ifstream is(file_name);

    is.seekg(pos);
    //std::cout << "position: " << pos << std::endl;
    //std::cout << "length of section: " << length_of_section << std::endl;

    if (!is)
    {
        std::cerr << "Could not open " << file_name << '\n';   
        return;
    }
        char ch;
        int loop_count{0};
        while (is.get(ch) && (loop_count < length_of_section))
        {
            ++loop_count;
            //std::cout << "ch: " << ch << std::endl;
            if (std::isspace(static_cast<unsigned char>(ch)))
                continue; 

            int ch_as_int = static_cast<int> (ch);
            
            //std::cout << ch << std::endl;
            int index =  ch_as_int - 65;
            //std::cout << "index: " << index << std::endl;
            if (index > ((90-65)+1))
                std::cout << "ERROR: " << index << std::endl;
            map.at(index)++;
        }
}

std::vector<int> join_maps(const std::vector<std::vector<int>> maps){
    std::vector<int> map(26);

    //std::cout << "here is the number of maps available: " << maps.size() << std::endl;
    int j = 0;
    for (auto sub_map : maps)
    {
        //std::cout << "adding map # " << j << std::endl;
        //std::cout << "here is the submap size: " << sub_map.size() << std::endl;
        for (int i =0; i < sub_map.size(); ++i)
        {
            map.at(i) += sub_map.at(i);
        }
        ++j;
    }
    return map;
}

void compare_maps(const std::vector<int> & map_1, const std::vector<int> & map_2){
    if (map_1.size() != map_2.size()){
        std::cerr << "Maps for comparison don't match in size." << std::endl;
        return;
    }
    for (int i{0}; i < map_1.size(); ++i){
        int amount1 = map_1.at(i);
        int amount2 = map_2.at(i);

        if (amount1 != amount2){
            std::cout << "Maps don't match at " << static_cast <unsigned char> (i+65) << ": " << amount1 << " vs " << amount2 << std::endl;
        }
    }
}

void mmap_parse(const std::string file_name, std::vector<int>& map)
{
    std::uintmax_t file_size = std::filesystem::file_size(file_name);
    unsigned int num_threads = std::thread::hardware_concurrency();
    int stride = file_size / num_threads;
    int remainder = file_size % num_threads;

    std::vector<std::vector<int>> maps(num_threads, std::vector<int>(26));

    int fd = open(file_name.c_str(), O_RDONLY);
    if (fd == -1)
        {err(EXIT_FAILURE, "open");
        return;}

    char* addr = static_cast<char *> (mmap(NULL, file_size, PROT_READ, MAP_PRIVATE, fd, 0));
    
    if (addr == MAP_FAILED)
        err(EXIT_FAILURE, "mmap");
    {
        std::vector<std::jthread> threads;
        
        //std::cout <<  "num threads: " << num_threads << std::endl;

        for (int i{0}; i < num_threads; ++i)
        {
            //std::cout << "thread: " << i << " fired off\n";
            if (i == (num_threads -1))
                threads.emplace_back(mmap_sub_parse, addr, std::ref(maps[i]), (i*stride), stride + remainder);
            else
                threads.emplace_back(mmap_sub_parse, addr, std::ref(maps[i]), i*stride, stride);
        }   
    }

    
    map = join_maps(maps);
}

void mt_parse(const std::string file_name, std::vector<int>& map)
{
    std::uintmax_t file_size = std::filesystem::file_size(file_name);
    unsigned int num_threads = std::thread::hardware_concurrency();
    int stride = file_size / num_threads;
    int remainder = file_size % num_threads;

    //std::cout << "STRIDE: " << stride << std::endl;
    //std::cout << "FILE SIZE: " << file_size << std::endl;
    //std::cout << "REMAINDER: " << remainder << std::endl;

    std::vector<std::vector<int>> maps(num_threads, std::vector<int>(26));

    {
        std::vector<std::jthread> threads;
        
        //std::cout <<  "num threads: " << num_threads << std::endl;

        for (int i{0}; i < num_threads; ++i)
        {
            //std::cout << "thread: " << i << " fired off\n";
            if (i == (num_threads -1))
                threads.emplace_back(sub_parse, file_name, std::ref(maps[i]), (i*stride), stride + remainder);
            else
                threads.emplace_back(sub_parse, file_name, std::ref(maps[i]), i*stride, stride);
        }   
    }
    map = join_maps(maps);
}

const int64_t parsing_wrapper(const std::string file_name, std::vector<int>&map, void (parser(const std::string, std::vector<int>&map))){
    auto start = std::chrono::steady_clock::now();
    parser(file_name, map);
    auto end = std::chrono::steady_clock::now();

    auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);
    //std::cout << duration.count() << "muS\n" << duration.count() / 1'000'000.0f << "s" << std::endl;
    return duration.count();
}

void pretty_print(const std::string function_name, const uint16_t duration )
{
    std::cout << function_name << ": " << duration << "ms" << std::endl;
}

int main()
{
    std::vector<int> map1((90-65)+1);
    std::vector<int> map2((90-65)+1);
    std::vector<int> map3((90-65)+1);

    //unsigned int num_threads = std::thread::hardware_concurrency();
    //std::cout << "num threads: " << num_threads << std::endl;

    //std::cout << __cplusplus << std::endl;

    //create_test_file(3'000'000'000);
    
    float baseline = parsing_wrapper("output.txt", map2, naive_parse);
    float mt_time = parsing_wrapper("output.txt", map1, mt_parse);
    float mmap_time = parsing_wrapper("output.txt", map3, mmap_parse);

    compare_maps(map1, map2);
    compare_maps(map2, map3);
    compare_maps(map1, map3);


    std::cout << "Test file size: " << std::filesystem::file_size("output.txt") << std::endl;
    pretty_print("baseline", baseline);
    pretty_print("multithreaded", mt_time);
    pretty_print("mmap mt", mmap_time);

    // std::cout << "Multithreaded vs baseline:" << baseline/mt_time << std::endl;
    // std::cout << "mmap multithreaded vs baseline"
    // std::cout << "\nSpeed Up: " << (abs(t2-t1)/t2)*100 << "%\n";

    //display_map(map1);
    return 0;

}
