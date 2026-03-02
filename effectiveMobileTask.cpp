#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <windows.h>


using namespace std;

struct ListNode
{
    ListNode *prev = nullptr;
    ListNode *next = nullptr;
    ListNode *rand = nullptr;
    std::string data;
};

void freeList(ListNode* head) {
    ListNode* current = head;
    while (current) {
        ListNode* nextNode = current->next;
        delete current; // освобождаем память текущего узла
        current = nextNode;
    }
}

void serializeLinkedList(ListNode* head, const std::vector<int>& randIndices, const std::string& filename)
{
    if (!head) return;

    std::ofstream out(filename, std::ios::binary);
    if (!out.is_open())
    {
        std::cerr << "Ошибка открытия файла для записи\n";
        return;
    }

    std::vector<ListNode*> nodes;
    ListNode* cur = head;
    while (cur)
    {
        nodes.push_back(cur);
        cur = cur->next;
    }

    if (nodes.size() != randIndices.size())
    {
        std::cerr << "Ошибка: размер списка и вектора индексов rand не совпадает\n" << nodes.size() << " " << randIndices.size();
        return;
    }

    int count = static_cast<int>(nodes.size());
    out.write(reinterpret_cast<char*>(&count), sizeof(count));

    for (size_t i = 0; i < nodes.size(); ++i)
    {
        uint16_t strSize = static_cast<uint16_t>(nodes[i]->data.size());
        out.write(reinterpret_cast<char*>(&strSize), sizeof(strSize));

        out.write(nodes[i]->data.c_str(), strSize);

        out.write(reinterpret_cast<const char*>(&randIndices[i]), sizeof(int));
    }

    out.close();
}

ListNode* deserializeLinkedList(const std::string& filename)
{
    std::ifstream in(filename, std::ios::binary);
    if (!in.is_open())
    {
        std::cerr << "Ошибка открытия файла\n";
        return nullptr;
    }

    int numNodes = 0;
    in.read(reinterpret_cast<char*>(&numNodes), sizeof(int));

    if (numNodes <= 0)
        return nullptr;

    std::vector<int> randIndices;
    std::vector<ListNode*> nodes;

    ListNode* head = new ListNode();
    ListNode* cur = head;

    for (int i = 0; i < numNodes; i++)
    {
        short strSize = 0;
        in.read(reinterpret_cast<char*>(&strSize), sizeof(short));

        std::string str(strSize, '\0');
        in.read(&str[0], strSize);
        cur->data = str;

        int randIdx = 0;
        in.read(reinterpret_cast<char*>(&randIdx), sizeof(int));
        randIndices.push_back(randIdx);

        nodes.push_back(cur);

        if (i < numNodes)
        {
            cur->next = new ListNode();
            cur->next->prev = cur;
            cur = cur->next;
        }
    }

    cur = cur->prev;
    delete cur->next;
    cur->next = nullptr;

    // Restore random pointers
    for (int i = 0; i < numNodes; i++)
    {
        if (randIndices[i] >= 0 && randIndices[i] < numNodes)
            nodes[i]->rand = nodes[randIndices[i]];
    }

    in.close();
    return head;
}

int main()
{
    SetConsoleOutputCP(CP_UTF8);

    std::string fname = "inlet.in";
    std::ifstream file(fname);

    ListNode *headNode = new ListNode;
    ListNode *curNode = headNode;

    if (!file.is_open())
    {
        std::cout << "Ошибка открытия файла\n";
        return 1;
    }

    std::string input;
    std::vector<int> randInd;
    std::vector<ListNode *> randPointers;

    int j = 0;
    while (std::getline(file, input))
    {

        size_t pos = input.find_last_of(';');

        if (pos != std::string::npos && pos + 1 < input.size())
        {
            std::string data = input.substr(0, pos);
            std::string numberStr = input.substr(pos + 1);

            int number = std::stoi(numberStr);

            randInd.push_back(number);
            randPointers.push_back(curNode);
            curNode->data = data;

            curNode->next = new ListNode();
            curNode = curNode->next;
            curNode->prev = randPointers[j];
            j++;

        }
        else
        {
            std::cout << "Некорректный формат строки\n";
        }
    }
    file.close();

    ListNode *toDelete = curNode; 
    curNode = curNode->prev;

    delete toDelete;
    curNode->next = nullptr;

    for (size_t i = 0; i < randPointers.size(); i++)
    {
        if (randInd[i] >= 0 && randInd[i] < randPointers.size())
        {
            randPointers[i]->rand = randPointers[randInd[i]];
        } 
    }


    curNode = headNode;
    int k = 0;
    while (curNode)
    {
        cout << k << " : "<< curNode->data << " " << curNode->rand << " \n";
        curNode = curNode->next;
        k++;
    }

    std::string ofname = "outlet.out";

    serializeLinkedList(headNode, randInd, ofname);
    freeList(headNode);
    headNode = nullptr;
    randInd.clear();
    randPointers.clear();

    std::string ifname = "outlet.out";

    headNode = deserializeLinkedList(ifname);
    
    curNode = headNode;

    k = 0;
    while (curNode)
    {
        cout << k << " : "<< curNode->data << " " << curNode->rand << " \n";
        curNode = curNode->next;
        k++;
    }

    freeList(headNode);
    headNode = nullptr;

    return 0;
}