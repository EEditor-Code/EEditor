#include "CppInfo.h"

EString CppInfo::Variable::getStrForDebug()
{
    EString str;
    str = this->typeName + " " 
        + this->name;
    if (!this->userData.empty())
    {
        str += EString(" G:") + this->userData;
    }
    return str;
}

EString CppInfo::Function::getStrForDebug()
{
    EString str;
    str = "Function: ";
    str += this->returnType + " " 
         + this->name + "(" ;

    for(int i = 0 ; i < parameterList.size(); i++)
    {
        str += parameterList[i]->getStrForDebug();
    }

    str += ")";

    str += EString("ifPureVirtual=") + std::to_string(this->ifPureVirtual) + " ";
    str += EString("G:=") + this->userData;
    str += "\n";
    return str;
}

EString CppInfo::Enum::getStrForDebug()
{
    EString str;
    str = "Enmu: ";
    str += this->name + "\n" ;

    for(int i =0; i < this->typeList.size(); i++ )
    {
        str += this->typeList[i] + EString("=") + std::to_string(this->valueList[i]) + "\n";
    }

    return str;
}

void CppInfo::Class::copyFrom(ClassPtr c)
{
    this->name = c->name;
    this->parentNameList = c->parentNameList;

    this->constructorList = c->constructorList;
    this->destructorList = c->destructorList;

    this->variableList = c->variableList;
    this->functionList = c->functionList;
    this->enumList = c->enumList;
    this->ifPureVirtual = c->ifPureVirtual;
    this->userData = c->userData;
}

EString CppInfo::Class::getStrForDebug()
{
    EString str;
    str = "Class: -----------\n";
    str += this->name + "\n" ;
    str += EString("description=") + this->description+"\n";

    str += "parent=";
    for(int i = 0 ; i < parentNameList.size(); i++)
    {
        str += this->parentNameList[i] +",";
    }

    str += "\n";

    for(int i =0; i < this->constructorList.size(); i++ )
    {
        str += this->constructorList[i]->getStrForDebug() + "\n";
    }

    for(int i =0; i < this->destructorList.size(); i++ )
    {
        str += this->destructorList[i]->getStrForDebug() + "\n";
    }

    for(int i =0; i < this->variableList.size(); i++ )
    {
        str += this->variableList[i]->getStrForDebug() + "\n";
    }

    for(int i =0; i < this->functionList.size(); i++ )
    {
        str += this->functionList[i]->getStrForDebug() + "\n";
    }

    for(int i =0; i < this->enumList.size(); i++ )
    {
        str += this->enumList[i]->getStrForDebug() + "\n";
    }

    str += EString("ifPureVirtual=") + EStringUtil::boolValue(this->ifPureVirtual);
    str += "\n";

    return str;
}

EString CppInfo::CppCollection::getStrForDebug()
{
    EString str;
    str = "CppCollection: \n";
    
    for (std::map<EString, ClassPtr>::const_iterator it = mapClassPtr.begin();
         it != mapClassPtr.end(); ++it)
    {
        str += it->second->getStrForDebug();
    }

    for(int i = 0 ; i < listEnumPtr.size(); i++)
    {
        str += listEnumPtr[i]->getStrForDebug();
    }

    return str;
}
