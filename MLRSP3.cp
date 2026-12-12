#include <stdlib.h>
#include <fstream>
#include <iostream>
#include <math.h>
#include <string>
#include <cstring>
#include <cstdlib>

using namespace std;

struct TrainItem{
   int *classAttr;
   float *attr;
   int groupid;
};

unsigned long long int computations;
unsigned long long int computations1;
unsigned long long int sumcomp;

int ATTRIBUTES;
int CLASSES;

float distanceComputation(TrainItem[], int, int, bool);
void readTrainData(TrainItem[], char[], int);
void homogenity(TrainItem[], int, bool [], int);
bool checkIfAllHomogenous(bool[],int,TrainItem[], int);
int nextp(bool[],int);
int countLinesAttrs(char[], int&, int&);

int main(int argc, char *argv[]){
   static TrainItem *trainData;
   static float **classABsum;
   float matrix, max;
   int f, i, j, p1, p2, p, partitions;
   int dataNumV;
   static int *classABcount, **clcount;
   static bool *hom;

   unsigned long long sumd = 0;
   int sumc = 0;

   if (argc != 5){
      cout<<"ERROR. Number of parameters"<<endl;
      return 1;
   }

   char *fileName = (char*) malloc( sizeof(char) * strlen(argv[1])+2);
   char *fileName2 = (char*) malloc( sizeof(char) * strlen(argv[2])+2);

   strcpy(fileName,argv[1]);
   strcat(fileName,"X");
   strcpy(fileName2,argv[2]);
   strcat(fileName2,"X");

   if (!isdigit(*argv[3])){
      cout<<"ERROR. Folds number must be numeric"<<endl;
      return 1;
   }

   int FOLDS=atoi(argv[3]);
   if (FOLDS < 1){
       cout<<"Error: number of FOLDS"<<endl;
       return 1;
   }

   if (!isdigit(*argv[4])){
      cout<<"ERROR. labels must be numeric"<<endl;
      return 1;
   }
   CLASSES=atoi(argv[4]);
   
   if (CLASSES < 1){
       cout<<"Error: number of labels"<<endl;
       return 1;
   }  
   

   for (f=1; f<=FOLDS; f++){
      fileName[strlen(fileName)-1]=f+'0';
      fileName2[strlen(fileName2)-1]=f+'0';

      if (countLinesAttrs(fileName, dataNumV, ATTRIBUTES)){
         cout<<"File "<<fileName<<" does not exist"<<endl;
         return 1;
      }

      classABcount = new int[dataNumV];
      hom = new bool[dataNumV];


      computations=0;
      computations1=0;

      classABsum = new float*[dataNumV];
      clcount = new int*[dataNumV];
      
      for (i=0; i<dataNumV; i++){
         classABsum[i] = new float[ATTRIBUTES];
         clcount[i] = new int[CLASSES];
         hom[i]=false;
         classABcount[i]=0;
         for (j=0; j<ATTRIBUTES; j++){
            classABsum[i][j]=0;
         }
         for (j=0; j<CLASSES; j++){
            clcount[i][j]=0;
         }
         
      }

      trainData = new TrainItem[dataNumV];
      		
      readTrainData(trainData, fileName, dataNumV);

      partitions=1;

      while (!checkIfAllHomogenous(hom, partitions, trainData, dataNumV)){
         p=nextp(hom, partitions);
         if (p==-1){cout<<"lathos"<<endl;}
         
         //find the furthest pair (p1 and p2) of points in p
         max=-1;
         p1=-1;
         p2=-1;
         for (i=0; i<dataNumV; i++){
            if  (trainData[i].groupid==p){
               for (j=i+1; j<dataNumV; j++){
                  if (trainData[j].groupid==p){
                     matrix=distanceComputation(trainData, i, j, true);
                     if (matrix>max){
                        max=matrix;
                        p1=i; 
                        p2=j;
                     }
                  }
               }
            }
         }

         partitions=partitions+1;

         trainData[p1].groupid=p;
         trainData[p2].groupid=partitions;
		 
		 //each item in p is placed to the partitions of the closest edge (p1 and p2)  	
         for (i=0; i<dataNumV; i++){
            if (trainData[i].groupid==p){
               if ((i!=p1) && (i!=p2)){ 
                  if (distanceComputation(trainData, i, p1, false)<=distanceComputation(trainData, i, p2, false)){
                     trainData[i].groupid=p;
                  }
                  else{
                     trainData[i].groupid=partitions;
                  }
               }
            }
         }
      }

      for (i=0; i<dataNumV; i++){
         classABcount[trainData[i].groupid-1]++; //counter per partition
         //sum of each attribute of each partition
         for (j=0; j<ATTRIBUTES; j++){
            classABsum[trainData[i].groupid-1][j]=classABsum[trainData[i].groupid-1][j]+trainData[i].attr[j];
         }
         //count each label in each partition  
         for (j=0; j<CLASSES; j++){
			clcount[trainData[i].groupid-1][j]=clcount[trainData[i].groupid-1][j]+trainData[i].classAttr[j];
		 }
      }
      //compute the average point (representative point) for each partition
      for (i=0; i<partitions; i++){
         for (j=0; j<ATTRIBUTES; j++){
            classABsum[i][j]=(float)classABsum[i][j]/(float)classABcount[i];
         }
      }

      ofstream out1;
      out1.open(fileName2);
      for (i=0; i<partitions; i++){
         for (j=0; j<ATTRIBUTES; j++){
            out1<<classABsum[i][j]<<"\t";
         }
         //the instance bellongs to jth label if more than the half instances in i bellong to j
		 for (j=0; j<CLASSES; j++){
			if (clcount[i][j] > classABcount[i] / 2){
				if (j < CLASSES-1)
					out1<<"1"<<"\t";
				else
					out1<<"1"<<endl;
			}
			else{
				if (j < CLASSES-1)
					out1<<"0"<<"\t";
				else
					out1<<"0"<<endl;
			}
         }         
      }
      out1.close();

      if (f == 1){
         cout<<"Classes: "<<CLASSES<<endl;
         cout<<"Attributes:"<<ATTRIBUTES<<endl;
      }

      //cout<<"Computations for farthest points: "<<computations<<endl;
      //cout<<"other Computations: "<<computations1<<endl;
      //cout<<"Computations: "<<computations + computations1<<endl;

      cout<<"Fold: "<<f<<endl;
      cout<<"dataset size: "<<dataNumV<<endl;
      cout<<"Prototypes: "<<partitions<<endl;
      sumcomp = computations + computations1;
      cout<<"Computations: "<<sumcomp<<endl;

      sumd += sumcomp;
      sumc += partitions;
   }

   cout.precision(3);
   cout.setf(ios::fixed);
   cout<<"Avg. prototypes: "<<(float)sumc/(float)FOLDS<<endl;
   cout<<"Avg reduction rate: "<<(float)(1-((float)sumc/(float)FOLDS/(float)dataNumV))*100<<endl;
   cout<<"Avg computations: "<<(float)sumd/(float)FOLDS<<endl;

   return 0;
}

int nextp(bool hom[], int partitions){
   int i;
   for (i=0; i<partitions; i++){
      if (!hom[i]){
         return i+1;
      }
   }
   return -1;
}

bool checkIfAllHomogenous(bool hom[],int partitions, TrainItem trainData[], int dataNumV){
   int i;

   homogenity(trainData,partitions,hom, dataNumV);

   for (i=0; i<partitions; i++){
      if (!hom[i]){
         return false;
      }
   }
   return true;
}

float distanceComputation(TrainItem trainData[], int i, int j, bool f){
   float u, x;
   int k;
   x=0;

   if (f){
      computations++;
   }
   else{
      computations1++;
   }

   for (k=0; k<ATTRIBUTES; k++){
      u = trainData[i].attr[k] - trainData[j].attr[k];
      x=x + u * u;
   }
   return x;
}

void homogenity(TrainItem trainData[], int partitions, bool hom[], int dataNumV){
   int i, j, fp, p, countp;
   bool flag;
   int *cl = new int[CLASSES];
   
   for (p=1;p<=partitions; p++){
      if (hom[p-1]){
         continue;
      }
      fp=0;
      for (i=0; i<dataNumV; i++) {
         if (trainData[i].groupid==p){
            fp++;
            if (fp>1)
               break;
         }
      }

      if (fp<=1){
         hom[p-1]=true;
      }
      else{
         //check if the current partition is homogeneous
         flag=false;
         
		 for (i = 0; i<CLASSES; i++){
			cl[i] = 0;
		 }
		 countp=0; //count the items in partition
		 for (i=0; i<dataNumV; i++){
			if (trainData[i].groupid==p){
				countp++;
				for (j = 0; j<CLASSES; j++){
					cl[j] += trainData[i].classAttr[j];
				}
			}
		 }
		 for (i = 0; i<CLASSES; i++){
			if (cl[i] == countp){		  
				flag = true;
				break;
			}
		 }		 

         hom[p-1]=flag;
      }
   }
}

void readTrainData(TrainItem trainData[], char fileName[], int n){
   int i,j;

   ifstream dat;
   dat.open(fileName);

   i=0;
   for (i=0; i<n; i++){
      trainData[i].attr = new float[ATTRIBUTES];
	  trainData[i].classAttr = new int[CLASSES]; 
      for (j=0; j<ATTRIBUTES; j++){
         dat>>trainData[i].attr[j];
      }
      for (j=0; j<CLASSES; j++){
		dat>>trainData[i].classAttr[j];
	  }
      trainData[i].groupid=1;
   }
   dat.close();
}

int countLinesAttrs(char fileName[], int &lines, int &attrs){
   int i, c;

   ifstream dat;
   dat.open(fileName);

   if (!dat){
      return 1;
   }

   string lline;

   getline(dat, lline);
   c=0;
   for (i=0; i<(int)lline.length(); i++){
      if (lline[i] == '\t'){
         c++;
      }
   }
   dat.close();
   attrs = c+1;
   
   attrs = attrs - CLASSES;
cout<<CLASSES<<endl;
   dat.open(fileName);
   i=0;
   while (!dat.eof()){
      getline(dat, lline);
      i++;
   }

   lines = i-1;
   dat.close();
   return 0;
}

