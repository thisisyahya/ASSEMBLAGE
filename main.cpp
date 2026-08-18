#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <unordered_map>
#include <array>
#include <sstream>
#include <filesystem>
#include <cstdint>
#include <variant> // for parse() function as it can accept Node* and Assemblage*

namespace fs = std::filesystem;
using namespace std;
using types = variant<string, int, bool, float, char>;
constexpr size_t chunk_size = 1 * 1024;
int debug_count = 0;
enum class STATUS
{
    DB_CREATED,
    DB_CREATION_FAILED,
    DB_DONT_EXIST,
    DB_CORRUPTED,
    DB_OPENED,
    DB_ALREADY_EXIST,
    ERROR_DELETING_DATABASE,
    DB_DELETED,

    CLUTTER_CREATED,
    CLUTTER_DONT_EXIST,
    CLUTTER_CORRUPTED,
    CLUTTER_CREATION_FAILED,
    ERROR_CREATING_CLUTTER,
    ERROR_OPENING_CLUTTER,
    CLUTTER_OPENED,
    CLUTTER_ALREADY_EXIST,
    ERROR_DELETING_CLUTTER,
    CLUTTER_DELETED,

    NODE_CREATED,
    NODE_DOESNT_EXIST,
    NODE_CORRUPTED,
    NODE_CREATION_FAILED,

    TRANSACTION_SUCESS,
    TRANSACTION_PENDING,
    TRANSACTION_FAILED_AND_RESTORED,

    SCHEMA_TYPE_ERROR,
    SCHEMA_MISSING,
    SCHEMA_MISMATCHED,
    SCHEMA_FIELDS_MISMATCH,

    CONFIG_NOT_FOUND,
    CONFIG_CORRUPTED,
    CONFIG_BLOATED,
    ERROR_CREATING_MASTERCONFIG,
    CONFIG_CREATED_SUCESSFULLY,
    RECORDS_OPENED,
    ERROR_OPENING_CONFIG,
    MASTER_CONFIG_OPENED,
    RECORDS_DONT_EXIST,

    MOVED_TO_DB, // using '/' as clutter_name

    INVALID_SYNTAX,
    HYPOTHETICAL, // exception for uncaught error

    // temp errors
    SCHEMA_ALREADY_CREATED,
    SCHEMA_CORRUPTED

};

// future would have dates and string
enum class TYPES
{
    INT,
    INT_REQ,
    FLOAT,
    FLOAT_REQ,
    BOOLEAN,
    BOOLEAN_REQ,
    CHAR,
    CHAR_REQ,

    COUNTER, //(counter is auto incremented index)

    INT_INDEX,
    FLOAT_INDEX, // indexes are required by default and boolean and char cant be indexes)

    /*CONDITIONS*/
    TRUE,
    FALSE, // or 0 / 1
    GREATER_THAN,
    LESS_THAN,
    GREATER_THAN_EQUALTO,
    LESS_THAN_EQUALTO,
    EQUALTO,
    NOT_EQUALTO // EQUALTO = 1, NOT_EQUALTO = 0
};

class Node
{
}; // forward declaration
class Assemblage; // forward declaration

using dualPointor = variant<Assemblage *, Node *>;

struct s_map
{
    string key;
    int value;
};

class Assemblage
{
private:
    fs::path parentDir = "D:/C++ projects/ASSEMBLAGE";
    fs::path db_path;
    uint16_t offset;
    string clutter_name = "/"; // collection
    string db_name;
    vector<s_map> schema = {};
    STATUS status; // keeps track of currrent status of any function run in DB
    int id_till = 0;
    bool err_lck = false;

    // temporary datartypes

public:
    Assemblage(const string &dbName, int action) : db_name(dbName), db_path(parentDir / dbName)
    {
        if (err_lck)
        {
            cout << "---------------------------------------------------------\npausing further execution ---- ERROR_LOCK ---- error detected\n---------------------------------------------------------" << endl;
            return;
        }

        if (action == 1)
        {
            // check-1 : check if clutter already exist
            for (const auto &entry : fs::directory_iterator("D:/C++ projects/ASSEMBLAGE/"))
            {
                if (entry.path().filename().string() == db_name)
                {
                    err_lck = true;
                    status = STATUS::DB_ALREADY_EXIST;
                    cout << "DATABASE ALREADY EXIST!" << endl;
                    return;
                }
            }
            fs::create_directories(db_path);
            cout << "database created" << endl;
        }
        else if (action == 0)
        { // just open it

            if (fs::exists(db_path) && fs::is_directory(db_path))
            {
                status = STATUS ::DB_OPENED;
                cout << "database opened" << endl;
            }
            else
            {
                err_lck = true;
                status = STATUS ::DB_DONT_EXIST;
                cout << "DATABASE DONT EXIST!" << endl;
            }
            // this->db_name = "";
        }
    }

    Assemblage *clutter(const string clutter_name, int action)
    {
        if (err_lck)
        {
            cout << "---------------------------------------------------------\npausing further execution ---- ERROR_LOCK ---- error detected\n---------------------------------------------------------" << endl;
            return this;
        }

        if (clutter_name == "/")
        {
            this->clutter_name = "/";
            status = STATUS ::MOVED_TO_DB;
            cout << "moved to database" << endl;
            return this;
        }
        int schema_size = 0;

        if (action == 1 && clutter_name != "/") // '/' cant be cluter name because its reserved for going bacl to database parent directory
        {
            // check-1 : check if clutter already exist
            fs::path db_path = fs::path("D:/C++ projects/ASSEMBLAGE") / db_name;
            cout << db_path << endl;
            for (const auto &entry : fs::directory_iterator(db_path))
            {
                if (entry.path().filename().string() == clutter_name)
                {
                    err_lck = true;
                    status = STATUS::CLUTTER_ALREADY_EXIST;
                    cout << "CLUTTER ALREADY EXIST" << endl;
                    return this;
                }
            }

            fs::create_directory("D:/C++ projects/ASSEMBLAGE/" + db_name + "/" + clutter_name);
            fs::create_directory("D:/C++ projects/ASSEMBLAGE/" + db_name + "/" + clutter_name + "/logs");
            ofstream records("D:/C++ projects/ASSEMBLAGE/" + db_name + "/" + clutter_name + "/records.bin", ios::binary);
            ofstream config("D:/C++ projects/ASSEMBLAGE/" + db_name + "/" + clutter_name + "/config.bin", ios::binary);
            ofstream interceptor("D:/C++ projects/ASSEMBLAGE/" + db_name + "/" + clutter_name + "/logs/interceptor.bin", ios::binary);
            ofstream history("D:/C++ projects/ASSEMBLAGE/" + db_name + "/" + clutter_name + "/logs/history.json", ios::binary);
            if (records.is_open() && config.is_open() && interceptor.is_open() && history.is_open())
            {
                int header = 0; // 0 means its brand new, and elligebale for schema creation
                config.write(reinterpret_cast<const char *>(&header), sizeof(int));

                status = STATUS ::CLUTTER_CREATED;
                cout << "clutter created in config :" << header << endl;
                config.close();
                int headeri;
                cout << "\nreading header as double check\n"
                     << endl;
                ifstream configi("D:/C++ projects/ASSEMBLAGE/" + db_name + "/" + clutter_name + "/config.bin", ios::binary);
                configi.read(reinterpret_cast<char *>(&headeri), sizeof(int));
                cout << "header read : " << headeri << endl;

                records.close();

                interceptor.close();
                history.close();
            }
            else
            {
                status = STATUS ::ERROR_CREATING_CLUTTER;
                cout << "error creating clutter";
                err_lck = true; // error lock prevents further querry
            }

            return this;
        }
    
        else if (action == 0)
        {

            fs::path db_path = fs::path("D:/C++ projects/ASSEMBLAGE") / db_name;
            for (const auto &entry : fs::directory_iterator(db_path))
            {

                if (entry.is_directory() && entry.path().filename().string() == clutter_name)
                {
                    this->clutter_name = clutter_name;
                    status = STATUS ::CLUTTER_OPENED;
                    cout << "CLUTTER_OPENED" << endl;

                    fs::path config_path = db_path / clutter_name / "config.bin";
                    fs::path records_path = db_path / clutter_name / "records.bin";

                    if (fs::exists(records_path) && fs::is_regular_file(records_path))
                    {
                        status = STATUS ::RECORDS_OPENED;
                        cout << "records opened" << endl;

                        if (!fs::exists(config_path) || !fs::is_regular_file(config_path))
                        {
                            err_lck = true;
                            status = STATUS ::CONFIG_NOT_FOUND;
                            cout << "CONGIF_NOT_FOUND" << endl;
                        }
                        int size_array;

                        ifstream config("D:/C++ projects/ASSEMBLAGE/" + db_name + "/" + clutter_name + "/config.bin", ios::binary);
                        cout << "D:/C++ projects/ASSEMBLAGE/" + db_name + "/" + clutter_name + "/config.bin" << endl;
                        if (!config.is_open())
                        {
                            err_lck = true;
                            status = STATUS ::ERROR_OPENING_CONFIG;
                            cout << "ERROR OPENING COMFIG!" << endl;
                            return this;
                        }

                        int header, size_of_bitsmap, size_of_fields;
                        config.read(reinterpret_cast<char *>(&header), sizeof(int));
                        if (header == 0) // bug
                        {
                            err_lck = false; // a warning
                            status = STATUS ::SCHEMA_MISSING;
                            cout << "SCHEMA MISSING!" << endl;
                            // return this;
                        }
                        if (header != 0 && header != 1)
                        {
                            err_lck = true; // could be warning
                            status = STATUS ::SCHEMA_CORRUPTED;
                            cout << "SCHEMA CORRUPTED!" << endl;
                            return this;
                        }
                        if (header == 1)
                        {
                            // pass;
                            cout << "schema opened" << endl;
                        }
                        else
                        {
                            //  err_lck = true; // could be warning
                            status = STATUS ::SCHEMA_CORRUPTED;
                            cout << "SCHEMA CORRUPTED!" << endl;
                            return this;
                        }

                        config.read(reinterpret_cast<char *>(&size_of_bitsmap), sizeof(int));
                        config.read(reinterpret_cast<char *>(&size_of_fields), sizeof(int));

                        int bitsmap[size_of_bitsmap];
                        config.read(reinterpret_cast<char *>(bitsmap), sizeof(int) * size_of_bitsmap);
                        char fields[size_of_fields];
                        config.read(reinterpret_cast<char *>(fields), size_of_fields);

                        config.close();

                        // cout<<"---printing config---"<<endl;
                        // for(char c : fields){
                        //     if(c == '\0') cout<<" ";
                        //     cout<<c;
                        // }
                        //  cout<<endl;
                        string field;
                        int counter = 0;
                        for (int i = 0; i < sizeof(fields); i++)
                        {
                            if (fields[i] == '\0')
                            {
                                schema.push_back({field, bitsmap[counter++]});
                                field = "";
                                //schema_size += bitsmap[i];  //error was here (bitsmap[counter++])
                                switch(bitsmap[counter-1]){
                                  case 1 : {schema_size +=4; break;}
                                  case 2 : {schema_size += 4; break;}
                                  case 3 : {schema_size +=1; break;}
                                  case 4 : {schema_size += 1; break;}
                                }; 
                                continue;
                            }
                            field += fields[i];
                        }
//debugging
                        cout << "----Writing schema----" << endl;
                        for (auto entry : schema)
                        {
                            cout << entry.key << " : " << entry.value << endl;
                        }
                    }
                    else
                    {
                        err_lck = true;
                        status = STATUS ::RECORDS_DONT_EXIST;
                        cout << "RECORDS DONT EXIST!" << endl;
                    }

                    
        ifstream records(records_path, ios::binary);
        records.seekg(-schema_size, ios::end);
        cout<<"schema size : "<<schema_size<<endl;

                    return this;
                }
            }
            err_lck = true;
            status = STATUS ::CLUTTER_DONT_EXIST;
            cout << "CLUTTER_DONT_EXIST!" << endl;
        }

        return this;
    };

    static void parse(dualPointor ptr, uint8_t action = 0)
    { // action defines which level of complexity/detail you want in response, later we will be using enum for ease
        if (holds_alternative<Assemblage *>(ptr))
        {
        }
        else if (holds_alternative<Node *>(ptr))
        {
        }
    }

    Assemblage *schema_once(const vector<TYPES> &fieldTypes, const vector<string> &fields)
    {

        if (err_lck)
        {
            cout << "---------------------------------------------------------\npausing further execution ---- ERROR_LOCK ---- error detected\n---------------------------------------------------------" << endl;
            return this;
        }

        if (fieldTypes.size() != fields.size())
        {
            err_lck = true;
            this->status = STATUS::SCHEMA_MISMATCHED;
            cout << "SCHEMA MISMATCHED!" << endl;
            return this;
        }

        int header = 0;
        ifstream config("D:/C++ projects/ASSEMBLAGE/" + db_name + "/" + clutter_name + "/config.bin");
        config.seekg(0, std::ios::beg);
        config.read(reinterpret_cast<char *>(&header), sizeof(int));
        config.close();
        if (header != 0)
        {
            err_lck = true;
            status = STATUS ::SCHEMA_CORRUPTED;
            cout << "SCHEMA CORRUPTED (header is non zero)!" << header << endl;
            return this;
        }

        vector<char> temp_fields;
        for (const string &word : fields)
        {
            for (const char &letter : word)
            {
                temp_fields.push_back(letter);
            }
            temp_fields.push_back('\0'); // separator for words (C style legacy practice)
        }

        for (char letter : temp_fields)
        {
            if (letter == '\0')
                cout << " ";
            cout << letter;
        }
        cout << endl;

        int temp_bitsmap[fieldTypes.size()];

        for (int itr = 0; itr < fieldTypes.size(); itr++)
        {
            switch (fieldTypes[itr])
            {
            case TYPES ::INT:
            {                 // two wayas to store string, useing combined word (int+word) and mnaking array of characters
                offset += 4; // for int
                temp_bitsmap[itr] = 1; //1 for int

                break;
            }
            case TYPES ::FLOAT:
            {
                offset += 4; // for float
                temp_bitsmap[itr] = 2;  //2 for float

                break;
            }
            case TYPES ::BOOLEAN:
            {
                offset += 01; // 1 bit padding (qualifier) for char
                temp_bitsmap[itr] = 3;  //3 for boolean  

                break;
            }
            case TYPES ::CHAR:
            {
                offset += 01; // for char
                temp_bitsmap[itr] = 4;  //4 for char
                break;
            }
            // rest of the cases are pendig to be handled
            default:
            {
                err_lck = true;
                status = STATUS ::SCHEMA_TYPE_ERROR;
                cout << "\ninvalid datatype" << endl;
                return this;
                break;
            }
            }
        }

        int size_of_bitsmap = sizeof(temp_bitsmap) / 4;
        int size_of_fields = temp_fields.size();

        fs::path path = db_path / clutter_name / "config.bin";
        ofstream configo(path, ios::binary);
        if (configo.is_open())
        {

            int header = 1;
            configo.write(reinterpret_cast<const char *>(&header), sizeof(int));
            configo.write(reinterpret_cast<const char *>(&size_of_bitsmap), sizeof(int));
            configo.write(reinterpret_cast<const char *>(&size_of_fields), sizeof(int));
            configo.write(reinterpret_cast<char *>(temp_bitsmap), sizeof(temp_bitsmap)); // index length
            configo.write(reinterpret_cast<char *>(temp_fields.data()), temp_fields.size());

            configo.close();
            cout << "config created sucessfully" << endl;
            status = STATUS ::CONFIG_CREATED_SUCESSFULLY;
        }
        else
        {
            status = STATUS ::ERROR_CREATING_MASTERCONFIG;
            cout << "\n error creating master config" << endl;
        }

        return this;
    }

    Assemblage *remove()
    {
        if (err_lck)
        {
            cout << "---------------------------------------------------------\npausing further execution ---- ERROR_LOCK ---- error detected\n---------------------------------------------------------" << endl;
            return this;
        }

        if (clutter_name == "/")
        {
            if (fs::exists(db_path))
            {
                if (fs::remove_all(db_path)) // indirect bool , but it returns no of directories removed
                {
                    status = STATUS ::DB_DELETED;
                    cout << "database deleted" << endl;
                }
                else
                { // it could be a warning
                    err_lck = true;
                    status = STATUS ::ERROR_DELETING_DATABASE;
                }
            }
            else
            { // could be a warning
                err_lck = true;
                status = STATUS ::DB_DONT_EXIST;
                cout << "DATABASE DONT EXIST TO BE DELETED" << endl;
            }
            return this;
        }

        fs::path target_path = db_path / clutter_name;
        if (fs::exists(target_path))
        {
            if (fs::remove_all(target_path))
            {
                status = STATUS ::CLUTTER_DELETED;
                std::cout << "clutter deleted" << endl;
            }
            else
            {
                err_lck = true; // could be a warning
                status = STATUS ::ERROR_DELETING_CLUTTER;
                cout << "ERROR_DELETING_CLUTTER" << endl;
            }
        }
        else
        {
            err_lck = true; // could be warning
            status = STATUS ::CLUTTER_DONT_EXIST;
            cout << "CLUTTER DONT EXIST TO BE DELETED";
        }
        return this;
    }

    Assemblage *create(const std::vector<std::string> &fields, const std::vector<std::vector<std::string>> &insertions)
    {
        if (err_lck)
        {
            cout << "---------------------------------------------------------\npausing further execution ---- ERROR_LOCK ---- error detected\n---------------------------------------------------------" << endl;
            return this;
        }

        vector<uint8_t> offset_buffer;
        fs::path interceptor_path = db_path / clutter_name / "logs/interceptor.bin";
        fs::path records_path = db_path / clutter_name / "records.bin";
        ofstream interceptor(interceptor_path, ios::binary | ios::app);

        if (interceptor.is_open())
        {
            // pass
        }
        else
        {
            cout << "interceptor not found" << endl;
        }

        // safety function to resolve conflict when error locked
        auto resolveConflict = [&]()
        {
            return true;
        };

        unordered_map<string, types> temp_record;
        vector<variant<int, float, bool, char>> temp_record_sorted;
        streamsize interceptr_size = 0;
        int i = 0, j = 0;
        cout<<"insertions size : "<<insertions.size()<<endl;
        for (const auto &insertion : insertions)
        {
             temp_record.clear();
            if (err_lck && interceptr_size > 0)
            { // truncate the interceptor file
                interceptor.close();
                fs::resize_file(interceptor_path, 0);
            }

            if (insertion.size() != schema.size())
            {
                err_lck = true;
                status = STATUS::SCHEMA_FIELDS_MISMATCH;
                cout << "DCHEMA FIELD MISMATCH(in create securty check-1)" << endl;
            }

            //  cout<<insertion.size()<<endl;
            temp_record.clear();
            for (j = 0; j < insertion.size(); j++)
            {
                
                string value = insertion[j];

                // 1. Use 'auto' for the lambda type
                auto field = [&]()
                {
                    for (const auto &field : schema)
                    {
                        if (field.key == fields[j])
                        {
                            return field; // Returns the matching s_map struct
                        }
                    }
                    // 2. Return a safe "not found" fallback struct if the loop finishes
                    return s_map{"NOT_FOUND", -1};
                };
                s_map sfield = field();
                // auto it = schema.find(fields[j]);
                // cout << it->second << endl;
                switch (sfield.value)
                {
                case -1:
                {
                    err_lck = true;
                    status = STATUS::SCHEMA_FIELDS_MISMATCH;
                    cout << "SCHEMA FIELD MISMATCH(in create)!" << endl;
                    break;
                }
                case 4: //for char 
                {
                    try
                    {
                        if (value.size() != 1)
                        {
                            err_lck = true;
                            status = STATUS ::SCHEMA_TYPE_ERROR;
                            //    return this;
                        }
                        char ch = value[0];
                        //   cout << "character : " << ch << endl;
                        temp_record.insert({sfield.key, ch});
                    }
                    catch (const exception &e)
                    {
                        err_lck = true;
                        status = STATUS ::SCHEMA_TYPE_ERROR;
                        cout << "error in character" << endl;
                        //    return this;
                    }
                    break;
                }
                case 3:  //for bool  
                {

                    try
                    {
                        if (value != "0" && value != "1")
                        {
                            err_lck = true;
                            status = STATUS ::SCHEMA_TYPE_ERROR;
                            //  cout << "error in bool" << endl;
                            //   return this;
                        }

                        bool bo = stoi(value);
                        //  cout << "boolean : " << bo << endl;
                        temp_record.insert({sfield.key, bo});
                    }
                    catch (const exception &e)
                    {
                        err_lck = true;
                        status = STATUS ::SCHEMA_TYPE_ERROR;
                        //  return this;
                    }
                    break;
                }
                case 1:  //for int
                {
                    try
                    {
                        int in = stoi(value);
                        // cout << "int : " << in << endl;
                        temp_record.insert({sfield.key, in});
                    }
                    catch (const std::exception &e)
                    {
                        err_lck = true;
                        status = STATUS ::SCHEMA_TYPE_ERROR;
                        cout << "error in integer" << endl;
                        //   return this;
                    }
                    break;
                }
                case 2:  //for float (4bytes)
                {
                    try
                    {
                        float fl = stof(value);
                        // cout << "float : " << fl << endl;
                        temp_record.insert({sfield.key, fl});
                    }
                    catch (const exception &e)
                    {
                        err_lck = true;
                        status = STATUS ::SCHEMA_TYPE_ERROR;
                        //  return this;
                        cout << "error in float" << endl;
                    }
                    break;
                }
                default:
                {
                    err_lck = true;
                    status = STATUS::SCHEMA_TYPE_ERROR;
                    cout << "default executes" << endl;
                    // return this;
                    break;
                }
                }
            }

            cout << "\n----Printing sorted_records---- : "<<schema.size()<<"\n";
            temp_record_sorted.clear();
            offset_buffer.clear();
            for (int i = 0; i < schema.size(); i++)
            {
                string val = schema[i].key;
                if (holds_alternative<int>(temp_record.at(val)))
                {
                    int in = get<int>(temp_record.at(val));
                    cout << "integer : " << in << endl;
                    temp_record_sorted.push_back(in);
                    const uint8_t *bytes = reinterpret_cast<uint8_t *>(&in);
                    offset_buffer.insert(offset_buffer.end(), bytes, bytes + sizeof(in));
                }
                else if (holds_alternative<float>(temp_record.at(val)))
                {
                    float fl = get<float>(temp_record.at(val));
                    cout << "float : " << fl << endl;
                    temp_record_sorted.push_back(fl);
                    const uint8_t *bytes = reinterpret_cast<uint8_t *>(&fl);
                    offset_buffer.insert(offset_buffer.end(), bytes, bytes + sizeof(fl));
                }
                else if (holds_alternative<bool>(temp_record.at(val)))
                {
                    bool bo = get<bool>(temp_record.at(val));
                    cout << "bool : " << bo << endl;
                    temp_record_sorted.push_back(bo);
                    const uint8_t *bytes = reinterpret_cast<uint8_t *>(&bo);
                    offset_buffer.insert(offset_buffer.end(), bytes, bytes + sizeof(bo));
                }
                else if (holds_alternative<char>(temp_record.at(val)))
                {
                    char ch = get<char>(temp_record.at(val));
                    cout << "integer : " << ch << endl;
                    temp_record_sorted.push_back(ch);

                    const uint8_t *bytes = reinterpret_cast<uint8_t *>(&ch);
                    offset_buffer.insert(offset_buffer.end(), bytes, bytes + sizeof(ch));
                }
                else
                {
                    cout << "mismatched : " << val << endl;
                }

                   cout<<"-----------------------\nwriting : "<<debug_count <<endl;
        debug_count++;
            }

          
            interceptor.write(
                reinterpret_cast<const char *>(offset_buffer.data()),
                offset_buffer.size());

            interceptr_size = interceptor.tellp();
            // int i = 0;
            // for (const auto &field : schema)
            // {
            //     if(holds_alternative<int>(temp_record.at(schema[i]))){
            //         int in = get<int>(schema[i]);
            //         temp_record_sorted.push_back(in);
            //     }
            //     else if(holds_alternative<float>(temp_record.at(schema[i]))){
            //         float in = get<float>(schema[i]);
            //         temp_record_sorted.push_back(in);
            //     }
            //     else if(holds_alternative<bool>(temp_record.at(schema[i]))){
            //         bool in = get<bool>(schema[i]);
            //         temp_record_sorted.push_back(in);
            //     }
            //     else if(holds_alternative<char>(temp_record.at(schema[i]))){
            //         char in = get<char>(schema[i]);
            //         temp_record_sorted.push_back(in);
            //     }else{
            //         //
            //     }

            //     i++;
            // }

            // std::cout << "\n----printing temp_record----\n"
            //           << std::endl;

            // for (const auto &[key, value] : temp_record)
            // {
            //     std::cout << key << " : ";

            //     if (std::holds_alternative<int>(value))
            //     {
            //         std::cout << std::get<int>(value);
            //     }
            //     else if (std::holds_alternative<std::string>(value))
            //     {
            //         std::cout << std::get<std::string>(value);
            //     }
            //     else if (std::holds_alternative<bool>(value))
            //     {
            //         std::cout << (std::get<bool>(value) ? "true" : "false");
            //     }
            //     else if (std::holds_alternative<float>(value))
            //     {
            //         std::cout << std::get<float>(value);
            //     }
            //     else if (std::holds_alternative<char>(value))
            //     {
            //         std::cout << std::get<char>(value);
            //     }

            //     std::cout << std::endl;
            // }
        }
        interceptor.close();

        ifstream interceptorr(interceptor_path, ios::binary);
        ofstream records(records_path, ios::binary | ios::app);
        vector<char> chunk(chunk_size);
       
        while (true)
        {
            interceptorr.read(chunk.data(), chunk_size);
            if (interceptorr.gcount() > 0)
            {
                records.write(chunk.data(), interceptorr.gcount());
                continue;
            }

            interceptorr.close();
            fs::resize_file(interceptor_path, 0);
            break;
        }

        return this;
    }
};


class Clutter;
int main()
{

    Assemblage db("STORE", 0); // 0 will open the database, 1 will create it if doenst exist else error
    db.clutter("products", 0); // 0 will open the clutter , 1 will create it if doesnt exist else error, -1 will close all clutters and point to database only
                               // will remove the full database, but db.clutter()->remove() will delete the specific clutter but its the same effect if clutter() ran before, and db.remove() runs aftrwards
                               // db.clutter("/", 0)->remove();
     //db.schema_once({TYPES::INT, TYPES::FLOAT, TYPES::BOOLEAN}, {"price", "weight", "inStock"}); // create schema once and forget
     db.create({"inStock", "price", "weight"}, {{"1", "1000", "345.67"}});
}
