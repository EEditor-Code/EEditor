
#include <ECommonDefines.h>
#include <FileInfo/EFileInfo.h>

#include <ClangFunction.h>
#include <AutogenCodeGenerator.h>

#include <fstream>
#include <iostream>
#include <map>
#include <string>
#include <vector>

int handleClassFile( const EString& fileName
                ,const EString& className 
                ,const EString& includePath
                ,const EString& outPutDir
                )
{
    // std::vector<CppInfo::CppFilePtr> filePtrList; 
    // EStringList fileNames;
    // EStringList classNames;
    // fileNames.push_back(fileName);
    // classNames.push_back(className);

    EStringList includePathList = EStringUtil::split(includePath, ";");

    CppInfo::CppFilePtr filePtr(new CppInfo::CppFile);
    filePtr->fileName = fileName;
    if(!className.empty())
    {
        filePtr->classNameList.push_back(className);
    }
    filePtr->incFilePathList = includePathList;

    CppInfo::CppCollectionPtr collPtr(new CppInfo::CppCollection);

    ClangFunction::fileToCollection(filePtr, collPtr);

    AutogenCodeGeneratorPtr codeGenPtr(new AutogenCodeGenerator);
    codeGenPtr->collectionToFiles(collPtr, outPutDir);

    //ELOG_INFO("collPtr=%s", collPtr->getStrForDebug().data());
    

    return 1;
}

// // 重定向std::cerr到一个空的std::stringstream
// class NullBuffer : public std::streambuf {
// public:
    // int overflow(int c) override {
        // return c;
    // }
// };

EString convertFileNameNormalToFileNameAutogen_h(const EString& fileName, const EString& outDir)
{
    EFileInfoPtr fileInfo2 = new EFileInfo(fileName);
    EString baseName = fileInfo2->getBaseName();
    
    EString fileNameAutogen = outDir+"/"+baseName.substr(0, baseName.size() - 2) + "_autogen.h";
    return fileNameAutogen;
}

EString convertFileNameNormalToFileNameAutogen_hpp(const EString& fileName, const EString& outDir)
{
    EFileInfoPtr fileInfo2 = new EFileInfo(fileName);
    EString baseName = fileInfo2->getBaseName();

    EString fileNameAutogen = outDir+"/"+baseName.substr(0, baseName.size() - 2) + "_autogen.hpp";
    return fileNameAutogen;
}

EString convertFileNameNormalToFileNameAutogen_plugin_hpp(const EString& fileName, const EString& outDir)
{
    EFileInfoPtr fileInfo2 = new EFileInfo(fileName);
    EString baseName = fileInfo2->getBaseName();

    EString fileNameAutogen = outDir+"/"+baseName.substr(0, baseName.size() - 2) + "_plugin_autogen.hpp";
    return fileNameAutogen;
}

void writePluginHpp(const EString& fileName, const EString& content)
{
    std::ofstream file(fileName.data());
    if (!file)
    {
        ELOG_ERROR("Failed to open file %s", fileName.data());
        return;
    }

    file << content.data() << std::endl;

    file.close();
}

namespace
{
struct CommandLineOptions
{
    EString className;
    EString outPutDir;
    EString fileName;
    EString includePath;
    EString pluginName;
    bool ifPluginName = false;
    bool ifGenerateDirectly = false;
};

void printUsage(const char* exeName)
{
    std::cout
        << "Usage: " << exeName << " -f <header> -o <outputDir> [options]\n"
        << "  -f, --fileName <path>   C++ header file; multiple files split by ';'\n"
        << "  -o, --outPutDir <dir>   output directory\n"
        << "  -c, --className <name>  class name in the header\n"
        << "  -i, --includePath <p>   include paths split by ';'\n"
        << "  -p, --pluginName <name> generate <name>_autogen.hpp\n"
        << "  -d, --ifGenerateDirectlyIgnoreFileInfo  ignore ExeReflection_fileInfo.txt\n"
        << "  -h, --help              show this help\n";
}

bool parseArgs(int argc, char* argv[], CommandLineOptions& options, bool& helpRequested)
{
    for (int i = 1; i < argc; ++i)
    {
        EString arg = argv[i];
        EString inlineValue;
        bool hasInlineValue = false;

        if (arg.rfind("--", 0) == 0)
        {
            const size_t pos = arg.find('=');
            if (pos != EString::npos)
            {
                inlineValue = arg.substr(pos + 1);
                arg = arg.substr(0, pos);
                hasInlineValue = true;
            }
        }

        const auto readValue = [&](EString& target) -> bool
        {
            if (hasInlineValue)
            {
                target = inlineValue;
                return true;
            }
            if (i + 1 >= argc)
            {
                std::cerr << "Missing value for " << arg << "\n";
                return false;
            }
            target = argv[++i];
            return true;
        };

        if (arg == "-f" || arg == "--fileName")
        {
            if (!readValue(options.fileName)) return false;
        }
        else if (arg == "-o" || arg == "--outPutDir")
        {
            if (!readValue(options.outPutDir)) return false;
        }
        else if (arg == "-c" || arg == "--className")
        {
            if (!readValue(options.className)) return false;
        }
        else if (arg == "-i" || arg == "--includePath")
        {
            if (!readValue(options.includePath)) return false;
        }
        else if (arg == "-p" || arg == "--pluginName")
        {
            if (!readValue(options.pluginName)) return false;
            options.ifPluginName = true;
        }
        else if (arg == "-d" || arg == "--ifGenerateDirectlyIgnoreFileInfo")
        {
            options.ifGenerateDirectly = true;
        }
        else if (arg == "-h" || arg == "--help")
        {
            helpRequested = true;
            return true;
        }
        else
        {
            std::cerr << "Unknown option: " << arg << "\n";
            return false;
        }
    }

    if (options.fileName.empty())
    {
        std::cerr << "--fileName is required\n";
        return false;
    }
    if (options.outPutDir.empty())
    {
        std::cerr << "--outPutDir is required\n";
        return false;
    }
    return true;
}
}

int main(int argc, char *argv[])//
{
    CommandLineOptions options;
    bool helpRequested = false;
    if (!parseArgs(argc, argv, options, helpRequested))
    {
        printUsage(argv[0]);
        return 1;
    }
    if (helpRequested)
    {
        printUsage(argv[0]);
        return 0;
    }

    EString fileName = options.fileName;
    EString className = options.className;
    EString includePath = options.includePath;
    EString outPutDir = options.outPutDir;
    EString pluginName = options.pluginName;
    const bool ifPluginName = options.ifPluginName;
    const bool ifGenerateDirectly = options.ifGenerateDirectly;

    outPutDir = EStringUtil::replace(outPutDir, " ", "");
    // EString fileName= "/root/EEditor2/source/PluginDefault/EItemInPlugin.h";
    // EString className = "EItemInPlugin";
    // EString includePath = "/root/EEditor2/source/LibCommon";
    // EString outPutDir = "/root/EEditor2/source/PluginDefault/";

     // EString fileName= "PluginDefault/EItemInPlugin.h";
     // EString className = "EItemInPlugin";
     // EString includePath = "LibCommon";
     // EString outPutDir = "PluginDefault/";

    ELOG_INFO("Parameters:\nfileName=\"%s\"\nclassName=\"%s\"\nincludePath=\"%s\"\noutPutDir=\"%s\"\n"
            ,fileName.data()
            ,className.data()
            ,includePath.data()
            ,outPutDir.data());


    EStringList fileNameList = EStringUtil::split(fileName, ";");
    // if fileName is empty, fileNameList should be an empty array
    if(fileName.empty())
    {
        fileNameList.clear();
    }
    EStringList fileNameListAutogen;

    //setup fileNameListAutogen
    for (size_t i = 0; i < fileNameList.size(); ++i)
    {
        fileNameListAutogen.push_back(convertFileNameNormalToFileNameAutogen_h(fileNameList[i], outPutDir));
        fileNameListAutogen.push_back(convertFileNameNormalToFileNameAutogen_hpp(fileNameList[i], outPutDir));
        fileNameListAutogen.push_back(convertFileNameNormalToFileNameAutogen_plugin_hpp(fileNameList[i], outPutDir));
    }



    EString infoFileName = "ExeReflection_fileInfo.txt";
    EString inDirName = outPutDir.data();
    infoFileName = inDirName +"/"+infoFileName;
    bool ifModifiedTimeFileExist = false;
    std::map<EString, EString> mapFileNameToTime;

    //read modified time file
    std::ifstream file(infoFileName.data());
    if (!file.is_open() || ifGenerateDirectly) 
    {  
        ifModifiedTimeFileExist = false;
    }  
    else
    {
        ifModifiedTimeFileExist = true;
    }
    
    if(ifModifiedTimeFileExist == true)
    {
        std::string name;  
        std::string strTime;
        while (getline(file, name)) 
        {  
            if(name.size() < 2)
                break;

            std::getline(file, strTime);
            mapFileNameToTime[name] = strTime;
        }  
        file.close();  
    }
  
    //print mapFileNameToTime
    for (std::map<EString, EString>::const_iterator it = mapFileNameToTime.begin();
         it != mapFileNameToTime.end(); ++it)
    {
        ELOG_INFO("map from file name=%s, time=%s", it->first.data(), it->second.data());
    }

    //write modified time to file and find which file need to be handled.
    EStringList fileNameListFiltrated;
    std::ofstream outfile(infoFileName.data());
    if (!outfile.is_open()) 
    {
        ELOG_ERROR("failed to open file=%s", infoFileName.data());
    }
    else 
    {
        for (size_t i = 0; i < fileNameList.size(); ++i)
        {
            // EString fileNme = fileNameList[i];
            EFileInfoPtr fileInfo = new EFileInfo(fileNameList[i]);
            EString strTime = fileInfo->getModifiedTimeStr();
            
            if(mapFileNameToTime.find(fileNameList[i]) != mapFileNameToTime.end())
            {
                if(mapFileNameToTime[fileNameList[i]] != strTime)
                {
                    fileNameListFiltrated.push_back(fileNameList[i]);
                }
            }
            else 
            {
                fileNameListFiltrated.push_back(fileNameList[i]);
            }

            outfile<< fileNameList[i].data()<<"\n";
            outfile<<strTime.data()<<std::endl;
            // ELOG_DEBUG("filePath=%s, time=%s", fileNameList[i].data(), strTime.data());
        }
    
    }
    outfile.close();


    for (size_t i = 0; i < fileNameListFiltrated.size(); ++i)
    {
        handleClassFile(fileNameListFiltrated[i]
                ,className
                ,includePath
                ,outPutDir);
    }

    //generate plugin regist code content
    if(ifPluginName)
    {
        EString codePlugin;
        for (size_t i = 0; i < fileNameList.size(); ++i)
        {
            EString fileNamePluginRegist = convertFileNameNormalToFileNameAutogen_plugin_hpp(fileNameList[i], outPutDir);
            EFileInfoPtr fileInfoPtr = new EFileInfo(fileNamePluginRegist);
            EString codePluginRegist = "#include <";
            codePluginRegist += fileInfoPtr->getBaseName();
            codePluginRegist += ">\n";
            codePlugin += codePluginRegist;
        }
        // ELOG_DEBUG("codePlugin=%s", codePlugin.data());
        //
        const char* strData1 = R"(
void #PLUGIN_NAME#_registItem_autogen()
{
    /**regist type to EItemManager*/
    EItemPtr typeRoot = new EItem();
    typeRoot->setName("#PLUGIN_NAME#");

    #ITEM_REGIST_CALL#

    EItemManager::instance()->addToItemTypeRoot(typeRoot);
}
    )";

        const char* strData2 = R"(
    #ITEM_NAME#_registToPlugin(typeRoot);
    )";
        

        EString temp1 = strData1;
        temp1 = EStringUtil::replace(temp1, "#PLUGIN_NAME#", pluginName.data());

        EString temp2;
        for (size_t i = 0; i < fileNameList.size(); ++i)
        {
            EString temp3 = strData2;
            EFileInfoPtr fileInfoPtr = new EFileInfo(fileNameList[i]);
            temp3 = EStringUtil::replace(temp3, "#ITEM_NAME#", fileInfoPtr->getBaseNameWithoutExtension().data());
            temp2 += temp3;
        }
        
        temp1 = EStringUtil::replace(temp1, "#ITEM_REGIST_CALL#", temp2.data());
        codePlugin += temp1;

        EString fileNameCodePlugin = outPutDir+"/"+ pluginName + "_autogen.hpp";
        writePluginHpp(fileNameCodePlugin, codePlugin);
        fileNameListAutogen.push_back(fileNameCodePlugin);
    }

    //check if autogen file exist
    ELOG_INFO("Autogen result checking...");
    for (size_t i = 0; i < fileNameListAutogen.size(); ++i)
    {
        ELOG_INFO("fileName=%s", fileNameListAutogen[i].data());
        EFileInfoPtr fileInfo = new EFileInfo(fileNameListAutogen[i]);
        if(!fileInfo->exist())
        {
            ELOG_INFO("not exist");
        }
        else
        {
            ELOG_INFO("exist");
        }
    }

    //exit(0);

    return 0;
}
