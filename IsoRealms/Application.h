/*
 * Copyright 2025 Martin Brentnall
 *
 * This file is part of IsoRealms.
 *
 * IsoRealms is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * IsoRealms is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with IsoRealms.  If not, see <http://www.gnu.org/licenses/>.
 */
#pragma once

#include <condition_variable>
#include <iostream>
#include <functional>
#include <map>
#include <memory>
#include <mutex>
#include <queue>
#include <sstream>
#include <thread>
#include <vector>

#include <GL/glew.h>
#include <GL/gl.h>
#include <SFML/Window.hpp>
#include <SFML/OpenGL.hpp>
 
#include "Common/Point2D.h"
#include "Common/ScreenArea.h"
#include "DisplayResolution.h"
#include "Exception/ApplicationException.h"
#include "IComponentDefiner.h"
#include "Input/HatHandler.h"
#include "Persistence/JSONDocument.h"
#include "System.h"
 
namespace IsoRealms {
  class ComponentLoader;
  class ComponentSaver;
  class IComponentData;
  class ITreeSelectorObject;
  class JSONObject;
  class Options;
  class Project;
  
  /**
   * Thread pool allows tasks to be performed in parallel, and/or large tasks to
   * be divided into smaller chunks that can be performed independently.  Each
   * tasks consists of a vector of functions that take no arguments and return
   * no value, where all functions can be performed simultaneously.
   */ 
  class Application {
    private:
    inline static const std::string JSON_FULL_SCREEN = "fullScreen";
    inline static const std::string JSON_HEIGHT      = "height";
    inline static const std::string JSON_SETTINGS    = "settings";
    inline static const std::string JSON_WIDTH       = "width";

    inline static const std::string FILENAME_SETTINGS = "settings.json";
    
    /**
     * Task wrapper contains data regarding number of workers assigned to a task
     * and the progress of the task.
     */
    class Task {
      private:
      
      /**
       * Collection of task functions to be performed in parallel.
       */
      std::vector<std::function<void()>> cTask;
      
      /**
       * Number of worker threads assigned to this task.
       */
      unsigned int cWorkers;
      
      /**
       * Index of next task function to be performed.
       */
      unsigned int cFunctionIndex;
      
      /**
       * Mutex controls access to functions of the internal task.  Only one
       * thread may be obtaining a function at any given time.
       */
      std::mutex cFunctionMutex;
      
      /**
       * Flag to indicate that all functions of the internal task have been
       * completed.
       */
      bool cComplete;

      /**
       * Mutex controls access to fields that control completion of the task.
       */
      std::mutex cCompleteMutex;
      
      /**
       * Condition to be notified when the task has completed.  This may be used
       * to wait for a task to complete.
       */
      std::condition_variable cCompleteCond;
      
      public:
      
      /**
       * Construct a task with the specified internal task.
       *
       * @param task The internal task to execute.
       */
      Task(const std::vector<std::function<void()>> task);
      
      /**
       * Await completion of this task.  This function does not return until
       * after all functions of the task have been completed.
       */
      void wait();

      /**
       * Increment the worker count of this task.  This should be called once by
       * each thread that will execute functions of this task.
       */
      void addWorker();
      
      /**
       * Executes the next function of the internal task.
       *
       * @return true if more functions are available, otherwise false.
       */
      bool executeNextFunction();
      
      /**
       * Decrement the worker count of this task.  This should be called once by
       * each thread that added a worker after no more functions are available
       * within this task.  When the worker count reaches zero, this indicates
       * that all functions have been completed, thus any threads awaiting
       * completion of this task will resume.
       */
      void removeWorker();
    };
    
    std::mutex cMainThreadTaskMutex;                        /// Guards main-thread init task queue (filled from worker threads).
    std::queue<std::function<void()>> cMainThreadInitTasks; /// Initialisation tasks to be performed on the main thread.

    // Application window fields.
    sf::Window cWindow;                                   /// The application window.
    std::vector<DisplayResolution> cAvailableResolutions; /// List of available screen resolutions supported by the system.
    unsigned int cSelectedResolution;                     /// Index of application windows current screen resolution.
    bool cFullScreen;                                     /// Whether the application is fullscreen or not.
    
    // Threadpool fields.
    std::queue<std::shared_ptr<Task>> cTasks;      /// Tasks to be performed by this thread pool.
    std::vector<std::thread> cThreads;             /// Worker threads.
    unsigned int cWorkingThreads;                  /// Count for the number of working threads.
    std::condition_variable cTriggerCondition;     /// Condition to be triggered to begin execution of all tasks within the the task queue.
    std::mutex cTaskMutex;                         /// Mutex controls access to the task queue.
    bool cReleaseThreads = false;                  /// Set when the application is terminating to release all threads.

    // Input.
    HatHandler cHatHandler;

    std::mutex cCleanUpTaskMutex;
    std::queue<std::function<void()>> cMainThreadCleanUpTasks; /// Clean-up tasks to be performed on the main thread.

    /**
     * Set the application window and OpenGL view port dimensions according to
     * the current screen mode.
     */
    void resizeScreen();

    /**
     * Create the application window if it has not been created yet.
     */
    void ensureWindow();
    
    /**
     * Add the specified task to the task queue, then immediately trigger the
     * thread pool to begin working, in case it is not already working.  The
     * internal task object is returned.
     *
     * @param The task to start.
     * @return Internal task object representing the specified task.
     */
    Task* startTask(const std::vector<std::function<void()>> task);
    
    public:
    
    /**
     * Construct an IsoRealms application and perform global level
     * initialisation such as setting up the thread-pool.  The application
     * window is created when the project is ready to run.
     */
    Application();
    ~Application();

    /**
     * Set the application window title.
     *
     * @param name The new application window title.
     */
    void setName(const std::string& name);

    int run(Options& options);

    std::unique_ptr<IComponentDefiner> createComponentLoader(Project& project, const std::string& file, bool user);
    std::unique_ptr<IComponentDefiner> createComponentLoader(Project& project);
    std::unique_ptr<IComponentDefiner> createComponentSaver(Project& project, ProjectFile& file);
    std::unique_ptr<IComponentDefiner> createComponentSaver(Project& project);

    bool sameTreeSelectorProperties(IComponentData& componentData, const ITreeSelectorObject& left, const ITreeSelectorObject& right) const;
    void copyTreeSelectorProperties(IComponentData& componentData, ITreeSelectorObject& target, const ITreeSelectorObject& source);
    void copyDefinedProperties(IComponentData& componentData, const std::function<void(IComponentDefiner&)>& defineTarget, const std::function<void(IComponentDefiner&)>& defineSource, const Options& hint = IComponentDefiner::HINT_INLINE_IMMEDIATE);
    void applyTreeSelectorProperties(IComponentData& componentData, ITreeSelectorObject& item, JSONObject object, const Options& hint = IComponentDefiner::HINT_INLINE_IMMEDIATE);

    JSONDocument createDocument();
    JSONDocument openDocument(const std::string& name);

    /**
     * Main loop function for threads in the pool.  This should not be called
     * by the main thread.
     */
    void loop(int threadID);
    void cleanUp();
    void mainThreadInit(std::function<void()> task);
    void initMainThread();
    std::vector<DisplayResolution> getAvailableDisplayResolutions() const;
    DisplayResolution getDisplayResolution() const;
    bool isFullScreen() const;
    void setDisplayResolution(DisplayResolution resolution, bool fullscreen);
    float getScreenAspectRatio() const;
    Point2D normalise(const int x, const int y) const;
    float normalise(const int pixels) const;
    ScreenArea crop(const ScreenArea& area) const;
    bool isCropped(const ScreenArea& area) const;
    void setViewPort() const;
    void saveDefaultSettings() const;
    void executeAndWait(const std::vector<std::function<void()>> task);
    void executeAndReturn(const std::vector<std::function<void()>> task);
    void executeAndReturn(const std::function<void()> task);
    HatHandler& getHatHandler();
    void mainThreadCleanUp(std::function<void()> function);
  };
}
