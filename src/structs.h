#pragma once
#include "constants.h"
#include <iostream>
#include <sstream>
#include <unordered_map>
#include <memory>
#include <vector>
#include <chrono>
#include <algorithm>
struct elementCoords;
struct edgeCoords
{
    int i;
    int j;
    edgeCoords(int i, int j):i(i),j(j){}
    bool isValid()
    {
        return ((i>-1) && (j>-1) && (j<bBHeight) && (i<bBWidth));
    }
    
    bool equals(edgeCoords edge)
    {
        return ((edge.i==i) && (edge.j==j));
    }
    // Remove the appropriate element and return true if this edge position is in a vector of edge positions
    bool removeIfInVector(std::vector<edgeCoords>& vec)
    {
        for (auto edge=vec.begin();edge!=vec.end(); ++edge)
        {
            edgeCoords e = *edge;
            if((e.i == i) && (e.j == j))
            {
                vec.erase(edge);
                return true;
            }
        }
        return false;
    }
    void addIfNotInVector(std::vector<edgeCoords>& vec)
    {
        bool add = true;
        for (auto edge=vec.begin();edge!=vec.end(); ++edge)
        {
            edgeCoords e = *edge;
            if((e.i == i) && (e.j == j))
            {
                add = false;
            }
        }
        if(add)
        {
            vec.push_back(edgeCoords(i,j));
        }
    }
    bool isInVector(std::vector<edgeCoords>& vec)
    {
        for (auto elem=vec.begin();elem!=vec.end();++elem)
        {
            edgeCoords e = *elem;
            if((e.i == i) && (e.j == j))
            {
                return true;
            }
        }
        return false;
    }
    /*
    Return the orientation of the edge, as judged by someone looking down at the board.
    For the bottom board, we still look from above, and imagine looking through the top board.
        Right-Up facing line: 'R'
        Left-Up  facing line: 'L'
        Vertical line:        'V'
    */
    char orientation()
    {
        if(j%2==0)
        {return 'V';}
        else if(i%2==0)
        {return 'L';}
        else
        {return 'R';}
    }

    /*
    Returns a boolean which allows the next edge-finding step to proceed quickly.
        In short, this logic table allows us to cross off 2 of 4 indices that an edge finding step would otherwise have to check
        in order to proceed along a boundary without double counting any edges.
    chosenEdge indices are defined as follows:
        Vertical Edges:
            0   1
             \ / 
              |
             / \  
            3   2
        Left Up Edges:
              3
              |   0
             / \ /
            2   |
                1
        Right Up Edges:
                0
            3   |
             \ / \
              |   1
              2
    */
    bool getNextEdgeFindingDirection(int chosenEdge)
    {
        char orientation = this->orientation();
        bool nextDir;
        switch(chosenEdge)
        {
            case 0:
                if     (orientation=='V'){nextDir = true;}
                else if(orientation=='L'){nextDir = false;}
                else   /*'R'*/           {nextDir = false;}
                break;
            case 1:
                if     (orientation=='V'){nextDir = false;}
                else if(orientation=='L'){nextDir = true;}
                else   /*'R'*/           {nextDir = false;}
                break;
            case 2:
                if     (orientation=='V'){nextDir = false;}
                else if(orientation=='L'){nextDir = true;}
                else   /*'R'*/           {nextDir = true;}
                break;
            case 3:
                if     (orientation=='V'){nextDir = true;}
                else if(orientation=='L'){nextDir = false;}
                else   /*'R'*/           {nextDir = true;}
                break;

        }
        return nextDir;
    }

    // Get the edge at the given index 0-3
    edgeCoords getAdjEdge(int chosenEdge)
    {
        char orientation = this->orientation();
        int outi=i;
        int outj=j;
        switch(chosenEdge)
        {
            case 0:
                if     (orientation=='V'){outi--; outj++;}
                else if(orientation=='L'){outi++;        }
                else   /*'R'*/           {        outj++;}
                break;
            case 1:
                if     (orientation=='V'){        outj++;}
                else if(orientation=='L'){outi++; outj--;}
                else   /*'R'*/           {outi++;        }
                break;
            case 2:
                if     (orientation=='V'){outi++; outj--;}
                else if(orientation=='L'){outi--;        }
                else   /*'R'*/           {        outj--;}
                break;
            case 3:
                if     (orientation=='V'){        outj--;}
                else if(orientation=='L'){outi--; outj++;}
                else   /*'R'*/           {outi--;        }
                break;
        }
        return edgeCoords(outi,outj);
    }
    std::unique_ptr<std::vector<elementCoords>> getAdjElements();
};
struct elementCoords
{
    int i;
    int j;
    elementCoords(int i, int j):i(i),j(j)
    {}

    bool isValid()
    {
        return ((i>-1) && (j>-1) && (j<bHeight) && (i<bWidth));
        //return ((i>0) && (j>0) && (j<bHeight-1) && (i<bWidth-1));
    }

    void print()
    {
        std::cout<< "(" << i << ", " << j << ")" << std::endl;
    }

    bool equals(elementCoords element)
    {
        return (element.i == i) && (element.j == j);
    }

    std::vector<edgeCoords> getValidSurroundingEdges()
    {
        // Get the coordinates of this element in the boundary board
        int boundi = 2*i;
        int boundj = 2*j;

        // Assemble all of the neighboring edge indices
        int edgeIndices[6][2] = {   
            {boundj+1,boundi-1},
            {boundj+1,boundi  },
            {boundj  ,boundi+1},
            {boundj-1,boundi+1},
            {boundj-1,boundi  },
            {boundj  ,boundi-1}
        };
        // Put all of the valid edge positions in a vector and return it
        std::vector<edgeCoords> surroundingEdges;
        for (int index=0; index<6; index++)
        {
            edgeCoords edge = edgeCoords(edgeIndices[index][1],edgeIndices[index][0]);
            if(edge.isValid())
            {
                surroundingEdges.push_back(edge);
            }
        }
        return surroundingEdges;
    }

    std::vector<elementCoords> getValidSurroundingElements()
    {
        // Assemble all of the neighboring edge indices
        int elementIndices[6][2] = {   
            {j+1,i-1},
            {j+1,i  },
            {j  ,i+1},
            {j-1,i+1},
            {j-1,i  },
            {j  ,i-1}
        };
        // Put all of the valid edge positions in a vector and return it
        std::vector<elementCoords> surroundingElements;
        for (int index=0; index<6; index++)
        {
            elementCoords element = elementCoords(elementIndices[index][1],elementIndices[index][0]);
            if(element.isValid())
            {
                surroundingElements.push_back(element);
            }
        }
        return surroundingElements;
    }
    // Get the valid second nearest neighbors
    std::vector<elementCoords> getValidSecondNearestElements()
    {
        // Assemble all of the second-neighboring element indices (starting from the top left and going clockwise)
        int elementIndices[12][2] = {   
            {j+2,i-2},
            {j+2,i-1},
            {j+2,i  },
            {j+1,i+1},
            {j  ,i+2},
            {j-1,i+2},
            {j-2,i+2},
            {j-2,i+1},
            {j-2,i  },
            {j-1,i-1},
            {j  ,i-2},
            {j+1,i-2}
        };
        // Put all of the valid edge positions in a vector and return it
        std::vector<elementCoords> surroundingElements;
        for (int index=0; index<12; index++)
        {
            elementCoords element = elementCoords(elementIndices[index][1],elementIndices[index][0]);
            if(element.isValid())
            {
                surroundingElements.push_back(element);
            }
        }
        return surroundingElements;
    }
    // Add an element if it is not already in a give element coord vector
    void addIfNotInVector(std::vector<elementCoords>& vec)
    {
        bool add = true;
        for (auto elem=vec.begin();elem!=vec.end(); ++elem)
        {
            if(this->equals(*elem))
            {
                add = false;
            }
        }
        if(add){vec.push_back(elementCoords(i,j));}
    }
    bool isInVector(std::vector<elementCoords>& vec)
    {
        for (auto elem=vec.begin();elem!=vec.end();++elem)
        {
            elementCoords e = *elem;
            if((e.i == i) && (e.j == j))
            {
                return true;
            }
        }
        return false;
    }
};

struct ConsoleTimer
{
    std::chrono::time_point<std::chrono::high_resolution_clock> tBegin;
    std::chrono::time_point<std::chrono::high_resolution_clock> tEnd;
    std::chrono::duration<float> Dt;
    ConsoleTimer()
    {
        std::cout << "timer start" << std::endl;
        tBegin = std::chrono::high_resolution_clock::now();
    }
    ~ConsoleTimer()
    {
        tEnd = std::chrono::high_resolution_clock::now();
        Dt   = tEnd - tBegin;
        std::cout << Dt.count() << " seconds" << std::endl;
    }

};

struct ScreenPosition
{
    const double x;
    const double y;
};

struct Position
{
    float x;
    float y;
    public:
    Position add(Position v2){Position pos = {x+v2.x,y+v2.y}; return pos;}
    Position subtract(Position v2){Position pos = {x-v2.x,y-v2.y}; return pos;}
    Position scale(float scalar){Position pos = {scalar * x, scalar * y}; return pos;}
    void print(){std::cout << x << "," << y << std::endl;}
};
struct ParameterList
{
    std::string name;
    std::vector<float> parameters;
    ParameterList(std::string inputString, std::string inputName)
    {
        name = inputName;
        int begin_index = 0; 
        int end_index   = inputString.find_first_of(','); 
        std::string substring;
        while(end_index != std::string::npos)
        {
            substring = inputString.substr(begin_index, end_index-begin_index);
            float number = getNumber(substring);
            parameters.push_back(number);
            begin_index = end_index+1;
            end_index = inputString.find_first_of(',', begin_index);
        }
        substring = inputString.substr(begin_index);
        float number = getNumber(substring);
        parameters.push_back(number);
    }
    // Get the first number in a string, assuming the string does not start with a non-digit
    float getNumber(std::string substring)
    {
        float number = strtof(substring.c_str(),nullptr);
        return number;
    }
    void print()
    {
        std::cout << name << ":\n";
        for (float elem: parameters)
        {
            std::cout << elem << "\n";
        }
    }
};

struct ParameterDict
{
    std::unordered_map<std::string,float> dict;
    ParameterDict(float iNN=0, float i2NN=0, float cNN=0, float c2NN=0, float cC=0)
    {
        dict.insert({"iNN"  , iNN   });
        dict.insert({"i2NN" , i2NN  });
        dict.insert({"cNN"  , cNN   });
        dict.insert({"c2NN" , c2NN  });
        dict.insert({"cC"   , cC    });
    }
    ParameterDict(std::unordered_map<std::string,float> inputDict)
    {
        dict = std::move(inputDict);
    }
    std::string toString()
    {
        std::ostringstream osStream;
        for (auto iter = dict.begin(); iter != dict.end(); iter++)
        {
        osStream << iter->first << "_" << iter->second << ",";
        }
        std::string str = osStream.str();
        str.pop_back();
        std::replace(str.begin(),str.end(),'.','p');
        // SHOULD REPLACE . WITH p
        return str;
    }
};
// Templates
template<typename T>
void p(T val)
{
    std::cout << val << std::endl;
}

inline std::unique_ptr<std::vector<elementCoords>> edgeCoords::getAdjElements()
{
    auto adjElements = std::make_unique<std::vector<elementCoords>>();
    int outi = i/2;
    int outj = j/2;
    switch(this->orientation())
    {
        case('V'):
            adjElements->push_back(elementCoords(outi,outj));
            outi++;
            adjElements->push_back(elementCoords(outi,outj));
            break;
        case('L'):
            adjElements->push_back(elementCoords(outi,outj));
            outj++;
            adjElements->push_back(elementCoords(outi,outj));
            break;
        case('R'):
            outi++;
            adjElements->push_back(elementCoords(outi,outj));
            outi--;
            outj++;
            adjElements->push_back(elementCoords(outi,outj));
            break;
    }
    return adjElements;
}