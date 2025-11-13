/////////////////////////////////////
// Lab 7 - CPU Scheduling Simulation
// CS-475W-1 (Dr. Mao)
// Keegan Davis & Dominic Gusman
// (4/12/2025)
// LINUX Environment
/////////////////////////////////////
#include <iostream>
#include<vector>
#include<queue>
#include<fstream>
#include<sstream>
#include<algorithm>
#include<thread>
#include<chrono>
#include<ctime>

#define NUM_JOBS 30
#define JOB_ID_OFFSET 100
#define TOTAL_TIME 10000
#define NUM_PROCESSORS 3

const std::string jobInputFile = "jobs.txt";
const std::string eventFile = "event.txt";
const std::string jobStatsFile = "jobStats.txt";
const std::string processorOutputFile = "processorStats.txt";




// Processor class - defines simulated CPU
class Processor {
    private:
        int id;         // id
        int status;     // idle = 0, active = 1
        int idleTime;   // total time idle
        int activeTime; // total time active

    public:
        Processor(int id) : id(id) {
            status = 0;
            idleTime = 0;
            activeTime = 0;
        }
        bool isIdle(){ return status == 0;}

        void setActive(){status = 1;}
        void setIdle(){status = 0;}
        void setIdleTime(int i){idleTime = i;}

        int getID(){return id;}
        int getActive(){return activeTime;}
        int getIdle(){return idleTime;}

        void addActive(int i){activeTime += i;}
};



// Job class - defines simulated CPU process
class Job {
    private:
        int pid;
        int priority;
        int arrivalTime;
        int state;       // 0 = new, 1 = arrived, 2 = done
        int waitTime;
        int responseTime;
        int turnaroundTime; 
        int proID;
        int totalCPUtime;
        int momentOfResponse;
        int momentOfCompletion;

    public:
        std::vector<int> burstTimes;
        int index;

        Job(int pid, int priority, int arrival, std::vector<int> burstTimes){
            this->pid = pid;
            this->priority = priority;
            this->arrivalTime = arrival;
            this->burstTimes = burstTimes;
            index = 0;
            state = 0;
            waitTime = 0;
            responseTime = 0;
            turnaroundTime = 0;
            // set these to -1 for debugging
            proID = -1;
            momentOfCompletion = -1;
            momentOfResponse = -1;


            totalCPUtime = 0;
            for(int i = 0; i < burstTimes.size(); i+=2 ){
                    totalCPUtime += burstTimes[i];
            }
        }

        // getters for job class
        int getPID(){ return pid; }
        int getPriority(){ return priority; }
        int getArrival(){ return arrivalTime; }
        int getState(){ return state; }
        int getMomentOfResponse(){ return momentOfResponse;}
        int getMomentOfCompletion(){return momentOfCompletion;}
        int getCPUTime(){return totalCPUtime;}
        int getWaitTime(){return waitTime;}
        int getTurnaroundTime(){return turnaroundTime;}
        int getResponseTime(){return responseTime;}
        int getProcessor(){return proID;}

        // setters for job class
        void setState(int newState){ state = newState;}
        void setMomentResponseTime(int time){ momentOfResponse = time; }
        void setMomentOfCompletion(int time){momentOfCompletion = time;}
        void setArrivalTime(int time){arrivalTime = time;}
        void setResponseTime(int time){responseTime = time;}
        void setWaitTime(int time){waitTime = time;}
        void setTurnaroundTime(int time){turnaroundTime = time;}
        void setProcessor(int pid){proID = pid;}
};


// Event class - defines event stored in Future Event List (FEL)
class Event {
    private:
        int eventNum;
        int time;
        int type; // 1 = arrival, 2 = departure
        Job* job; // associated job

    public:
        Event(int eventNum, int time, int type, Job* job){
            this->eventNum = eventNum;
            this->time = time;
            this->type = type;
            this->job = job;
        }

        int getTime() const { return time; }
        int getType() const { return type; }
        Job* getJob() const { return job; }

};

// Comparison operator for Events based on time they occured
struct Compare {
    bool operator()(const Event& a, const Event& b) const {
        return a.getTime() > b.getTime();  // earlier time = higher priority
    }
};


// Multi-level Feedback Priority Queue
class Queue {
    private:
        std::queue<Job*> q1;
        std::queue<Job*> q2;
        std::queue<Job*> q3;
        int quantum1;
        int quantum2;

    public:
        Queue(int quantum1, int quantum2){
            this->quantum1 = quantum1;
            this->quantum2 = quantum2;
        }

        void push(Job* job, int priority){
            switch(priority){
                case 1:
                    q1.push(job);
                    break;
                case 2:
                    q2.push(job);
                    break;
                case 3:
                    q3.push(job);
                    break;
            }
        }   

        // pops from queues based on priority
        void pop(){
            if(!q1.empty()){
                q1.pop();
            } else if(!q2.empty()){
                q2.pop();
            } else if(!q3.empty()){
                q3.pop();
            }
        }

        // returns front of queues by priority
        Job* front(){
            if(!q1.empty()){
                return q1.front();
            } else if(!q2.empty()){
                return q2.front();
            } else if(!q3.empty()){
                return q3.front();
            }
            return nullptr;
        }

        bool empty(){
            if(q1.empty() && q2.empty() && q3.empty()){
                return true;
            }
            return false;
        }
};






// generate TXT file of jobs
void generateTxt(std::string filename){
    int lastArrival = 0;
    std::ofstream out("data/" + filename);

    // Generate random attributes for each job
    for(int i = 0; i < NUM_JOBS; i++){
        int priority = rand() % 3 + 1;
        int arrival = rand() % 4;
        out << i + JOB_ID_OFFSET << "," << priority << "," << arrival + lastArrival << ",";
        lastArrival += arrival;

        int numBursts = rand() % 5 + 1;
        for(int j = 0; j < numBursts; j++){
            out << rand() % 50 + 1;
            if(j < numBursts - 1){
                out << ",";
            }
        }
        if(i < NUM_JOBS - 1){
            out << "\n";
        }
        
    }
    out.close();
}

// create vector of Jobs
std::vector<Job> createJobs(std::string filename){
    std::vector<Job> jobs;
    std::ifstream file("data/" + filename);

    if(!file.is_open()){
        std::cout << "Failure to open file as INPUT!\n";
        return jobs;
    }

    std::string line;
    while(std::getline(file, line)){
        std::vector<int> tokens;
        std::stringstream ss(line);
        std::string token;
        while(std::getline(ss, token, ',')){
            tokens.push_back(std::stoi(token));
        }

        std::vector<int> burstTimes(tokens.begin() + 3, tokens.end());
        jobs.push_back(Job(tokens[0], tokens[1], tokens[2], burstTimes)); // create Job object
    }
    return jobs;
}

// fills processor vector with desired amount of processors by NUM_PROCESSORS
void createProcessor(std::vector<Processor> &proVec){
    for(int i = 0; i < NUM_PROCESSORS; i++){
        proVec.push_back(Processor(i));
    }
}

// queue or events for FEL and vector of all our processors
std::priority_queue<Event, std::vector<Event>, Compare> FEL;
std::vector<Processor> proVec;
Queue readyQueue(8, 16);

// global variables to keep track of FEL index and current time
int curTime = 0;
int nextEventID = 0;

// calculates how much to subtract from total CPU time left
int calcBurst(Job* job){
    int quantum;
    switch(job->getPriority()){
        case 1:
            quantum = 8;
            break;
        case 2:
            quantum = 16;
            break;
        case 3:
            quantum = 0;
            break;
    }

    // Determine burst 
    if(job->index < job->burstTimes.size()){
        int& burst = job->burstTimes[job->index];

        int cpuTime = burst;
        if(quantum != 0){
            cpuTime = std::min(quantum, burst);
        }

        // find remaining burst
        burst -= cpuTime;

        if(burst == 0){
            job->index++; // if CPU burst complete, inc index
        }

        return cpuTime;

    } else {
        return 0; // Job is complete
    }
    
}


void arrival(Job* job){
    // bool check so that we can check if a processor was found after out of for loop
    bool check = false;
    /* 
    for loop checks through processor vector to see if any of them are idle and then,
    1. sets found processor to active
    2. checks if this is the first response from CPU and sets moment of response appropriately
    3. calculates how long this CPU burst will last
    4. pushes event back to queue
    */
    for(int i = 0; i < NUM_PROCESSORS; i++){
        if(proVec[i].isIdle()){
            proVec[i].setActive();
            job->setProcessor(i);
            check = true;
            if(job->getState() == 0){
                job->setMomentResponseTime(curTime);
                job->setState(1);
            }
            int cpuTime = calcBurst(job);
            // add active
            if(cpuTime + curTime < TOTAL_TIME){
                proVec[i].addActive(cpuTime);
                FEL.push(Event(nextEventID++, curTime + cpuTime, 2, job));
                break;
            }           
        }
    }
    // if no open processor found, job pushed back to queue
    if(check == false){
        readyQueue.push(job, job->getPriority());
    }
}


void departure(Job* job){
    // set whatever processor this job is linked to idle and set job processor back to -1
    proVec[job->getProcessor()].setIdle();
    job->setProcessor(-1);

    if(!readyQueue.empty()){
        // schedule departure for next job
        Job* nextJob = readyQueue.front();
        readyQueue.pop();
        /*
        for loop checks to see which processor is open then,
        1. checks if this next job is coming to CPU for first time
        2. calculates next jobs CPU burst time
        3. pushes arrival event for next job to CPU
        */
        for (int i = 0; i < NUM_PROCESSORS; i++) {
            if (proVec[i].isIdle()) {
                nextJob->setProcessor(i);
                proVec[i].setActive();
                
                if(nextJob->getState() == 0){
                    nextJob->setMomentResponseTime(curTime);
                    nextJob->setState(1);
                }

                int cpuTime = calcBurst(nextJob);
                if(cpuTime + curTime < TOTAL_TIME){
                    proVec[i].addActive(cpuTime);
                    FEL.push(Event(nextEventID++, curTime + cpuTime, 2, nextJob));
                    break;
                }
            }
        }
    }

    // if index > burst vector then all actions done
    // otherwise schedule arrival event for this job
    if(job->index >= job->burstTimes.size()){
        // calculate stats
        job->setState(2);
        job->setMomentOfCompletion(curTime);
        job->setResponseTime(job->getMomentOfResponse() - job->getArrival());
        job->setTurnaroundTime(job->getMomentOfCompletion() - job->getArrival());
        job->setWaitTime(job->getMomentOfCompletion() - job->getCPUTime() - job->getArrival());
    } else if(job->index % 2 == 0){
        // Time Quantum
        FEL.push(Event(nextEventID++, curTime + 1, 1, job));
    } else{
        // I/O interrupt
        int ioTime = job->burstTimes[job->index];
        FEL.push(Event(nextEventID++, curTime + ioTime, 1, job));
        job->index++;
    }
}

// function to output desired data to a txt file
void eventOutputFile(Event done, std::string filename){
    std::ofstream output("output/" + filename, std::ios::app);
    if(!output.is_open()){
        std::cout << "Failure to open file as output.\n";
        return;
    }
    output << done.getJob()->getPID() << ", " << done.getTime() << ", " << done.getType() <<"\n";
    output.close();
}

// function to output needed stats to portray to file
void jobOutputFile(std::vector<Job> jobList, std::string filename){
    int totalWaitTime = 0;
    int totalResponseTime = 0;
    int totalTurnAroundTime = 0;
    int completed = 0;
    std::ofstream output("output/" + filename);
    if(!output.is_open()){
        std::cout << "Failure to open file as output.\n";
        return;
    }
    output << "PID, Arrival, CPU, Response, Turnaround, Wait, CompletionTime\n";
    for(int i = 0; i < jobList.size(); i++){
        output << jobList[i].getPID() << ", "  << jobList[i].getArrival() << ", " << jobList[i].getCPUTime() <<  ", " << jobList[i].getResponseTime() << ", " << jobList[i].getTurnaroundTime() << ", " << jobList[i].getWaitTime() << ", " << jobList[i].getMomentOfCompletion() <<"\n";
        totalResponseTime += jobList[i].getResponseTime();
        if(jobList[i].getState() == 2){
            completed++;
            totalWaitTime += jobList[i].getWaitTime();
            totalTurnAroundTime += jobList[i].getTurnaroundTime();
        }
    }
    // should these be divided by completed, or include incomplete jobs
    output << "\n Average wait time: " << (static_cast<float>(totalWaitTime)) / completed;//jobList.size();
    output << "\n Average response time: " << (static_cast<float>(totalResponseTime)) / jobList.size();
    output << "\n Average turnaround time: " << (static_cast<float>(totalTurnAroundTime)) / completed; //jobList.size();
    output << "\n Jobs completed: " << completed << "/" <<  NUM_JOBS;
    output.close();
}

void proOutputFile(std::vector<Processor> proVec, std::string filename){
    int totalActive = 0;
    int totalIdle = 0;
    std::ofstream output("output/" + filename);
    if (!output.is_open())
    {
        std::cout << "Failure to open file as output.\n";
        return;
    }
    output << "ID, idle time, active time\n";
    for (int i = 0; i < NUM_PROCESSORS; i++)
    {
        output << proVec[i].getID() << ", " << proVec[i].getIdle() << ", " << proVec[i].getActive() << "\n";
        totalActive += proVec[i].getActive();
        totalIdle += proVec[i].getIdle();
    }
    output << "Average active: " << static_cast<float>(totalActive)/proVec.size() << "\n";
    output << "Average idle: " << static_cast<float>(totalIdle)/proVec.size() << "\n";
    output.close();
}

int main(){
    int endTime = 0;
    srand(time(NULL));

    // Generate random CPU process
    generateTxt(jobInputFile);
    std::vector<Job> jobList = createJobs(jobInputFile);
    std::ofstream outp("output/" + eventFile);
    outp.close();

    // Create simulated processor and event list
    createProcessor(proVec);
    for(int i = 0; i < jobList.size(); i++){
        FEL.push(Event(nextEventID++, jobList[i].getArrival(), 1, &jobList[i]));
    }

    while(curTime < TOTAL_TIME && !FEL.empty()){
        Event imminent = FEL.top();            // determine next event
        curTime = imminent.getTime();          // update time
        eventOutputFile(FEL.top(), eventFile); // log event
        FEL.pop();                             // remove event
        switch(imminent.getType()){
            case 1:
                //std::cout << "time: A " << curTime << '\n';
                arrival(imminent.getJob());
                //std::this_thread::sleep_for(std::chrono::seconds(3));
                break;
            case 2:
                //std::cout << "time: D " << curTime << '\n';
                departure(imminent.getJob());
                //std::this_thread::sleep_for(std::chrono::seconds(3));
                break;
        }
        endTime= curTime;
    }

    // Log Data
    // std::cout << endTime << "\n";
    jobOutputFile(jobList, jobStatsFile);

    for (int i = 0; i < NUM_PROCESSORS; i++)
    {
        proVec[i].setIdleTime(endTime - proVec[i].getActive());
    }
    proOutputFile(proVec, processorOutputFile);
}