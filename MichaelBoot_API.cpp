/**
 * Task Manager REST API
 * Built with MichaelBoot Framework
 * 
 * @author Michael Semera
 */

#include "michaelboot.hpp"
#include <ctime>
#include <iomanip>

// ============================================================================
// ENTITIES (Similar to JPA Entities)
// ============================================================================

/**
 * Task priority enumeration
 */
enum class Priority {
    LOW, MEDIUM, HIGH, URGENT
};

/**
 * Task status enumeration
 */
enum class TaskStatus {
    TODO, IN_PROGRESS, COMPLETED, CANCELLED
};

/**
 * Task entity
 */
class Task {
private:
    long id;
    std::string title;
    std::string description;
    Priority priority;
    TaskStatus status;
    std::string createdAt;
    std::string updatedAt;
    std::string dueDate;
    std::string assignedTo;
    std::vector<std::string> tags;
    
public:
    Task() : id(0), priority(Priority::MEDIUM), status(TaskStatus::TODO) {}
    
    // Getters
    long getId() const { return id; }
    std::string getTitle() const { return title; }
    std::string getDescription() const { return description; }
    Priority getPriority() const { return priority; }
    TaskStatus getStatus() const { return status; }
    std::string getCreatedAt() const { return createdAt; }
    std::string getUpdatedAt() const { return updatedAt; }
    std::string getDueDate() const { return dueDate; }
    std::string getAssignedTo() const { return assignedTo; }
    std::vector<std::string> getTags() const { return tags; }
    
    // Setters
    void setId(long i) { id = i; }
    void setTitle(const std::string& t) { title = t; }
    void setDescription(const std::string& d) { description = d; }
    void setPriority(Priority p) { priority = p; }
    void setStatus(TaskStatus s) { status = s; }
    void setCreatedAt(const std::string& c) { createdAt = c; }
    void setUpdatedAt(const std::string& u) { updatedAt = u; }
    void setDueDate(const std::string& d) { dueDate = d; }
    void setAssignedTo(const std::string& a) { assignedTo = a; }
    void setTags(const std::vector<std::string>& t) { tags = t; }
    
    // Convert to JSON
    json toJson() const {
        return json{
            {"id", id},
            {"title", title},
            {"description", description},
            {"priority", priorityToString(priority)},
            {"status", statusToString(status)},
            {"createdAt", createdAt},
            {"updatedAt", updatedAt},
            {"dueDate", dueDate},
            {"assignedTo", assignedTo},
            {"tags", tags}
        };
    }
    
    // Create from JSON
    static Task fromJson(const json& j) {
        Task task;
        
        if (j.contains("id")) task.setId(j["id"]);
        if (j.contains("title")) task.setTitle(j["title"]);
        if (j.contains("description")) task.setDescription(j["description"]);
        if (j.contains("priority")) task.setPriority(stringToPriority(j["priority"]));
        if (j.contains("status")) task.setStatus(stringToStatus(j["status"]));
        if (j.contains("dueDate")) task.setDueDate(j["dueDate"]);
        if (j.contains("assignedTo")) task.setAssignedTo(j["assignedTo"]);
        if (j.contains("tags")) task.setTags(j["tags"].get<std::vector<std::string>>());
        
        return task;
    }
    
private:
    static std::string priorityToString(Priority p) {
        switch (p) {
            case Priority::LOW: return "LOW";
            case Priority::MEDIUM: return "MEDIUM";
            case Priority::HIGH: return "HIGH";
            case Priority::URGENT: return "URGENT";
            default: return "MEDIUM";
        }
    }
    
    static std::string statusToString(TaskStatus s) {
        switch (s) {
            case TaskStatus::TODO: return "TODO";
            case TaskStatus::IN_PROGRESS: return "IN_PROGRESS";
            case TaskStatus::COMPLETED: return "COMPLETED";
            case TaskStatus::CANCELLED: return "CANCELLED";
            default: return "TODO";
        }
    }
    
    static Priority stringToPriority(const std::string& s) {
        if (s == "LOW") return Priority::LOW;
        if (s == "HIGH") return Priority::HIGH;
        if (s == "URGENT") return Priority::URGENT;
        return Priority::MEDIUM;
    }
    
    static TaskStatus stringToStatus(const std::string& s) {
        if (s == "IN_PROGRESS") return TaskStatus::IN_PROGRESS;
        if (s == "COMPLETED") return TaskStatus::COMPLETED;
        if (s == "CANCELLED") return TaskStatus::CANCELLED;
        return TaskStatus::TODO;
    }
};

// ============================================================================
// REPOSITORY (Similar to Spring Data JPA Repository)
// ============================================================================

/**
 * Task repository for database operations
 */
class TaskRepository {
private:
    std::shared_ptr<DatabaseConnection> db;
    
public:
    TaskRepository(std::shared_ptr<DatabaseConnection> database) : db(database) {
        // Create table if not exists
        createTableIfNotExists();
    }
    
    void createTableIfNotExists() {
        std::string query = R"(
            CREATE TABLE IF NOT EXISTS tasks (
                id BIGINT AUTO_INCREMENT PRIMARY KEY,
                title VARCHAR(255) NOT NULL,
                description TEXT,
                priority VARCHAR(20) DEFAULT 'MEDIUM',
                status VARCHAR(20) DEFAULT 'TODO',
                created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP,
                updated_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP,
                due_date DATE,
                assigned_to VARCHAR(100),
                tags TEXT,
                INDEX idx_status (status),
                INDEX idx_priority (priority),
                INDEX idx_assigned_to (assigned_to)
            )
        )";
        
        try {
            db->executeQuery(query);
            std::cout << "✓ Tasks table ready" << std::endl;
        } catch (const std::exception& e) {
            std::cerr << "❌ Failed to create tasks table: " << e.what() << std::endl;
        }
    }
    
    Task save(const Task& task) {
        if (task.getId() == 0) {
            // Insert new task
            std::ostringstream query;
            query << "INSERT INTO tasks (title, description, priority, status, due_date, assigned_to, tags) VALUES ('"
                  << escapeString(task.getTitle()) << "', '"
                  << escapeString(task.getDescription()) << "', '"
                  << priorityToString(task.getPriority()) << "', '"
                  << statusToString(task.getStatus()) << "', ";
            
            if (task.getDueDate().empty()) {
                query << "NULL, ";
            } else {
                query << "'" << task.getDueDate() << "', ";
            }
            
            query << "'" << escapeString(task.getAssignedTo()) << "', '"
                  << tagsToString(task.getTags()) << "')";
            
            db->executeQuery(query.str());
            
            Task savedTask = task;
            savedTask.setId(db->getLastInsertId());
            savedTask.setCreatedAt(getCurrentTimestamp());
            savedTask.setUpdatedAt(getCurrentTimestamp());
            
            return savedTask;
        } else {
            // Update existing task
            std::ostringstream query;
            query << "UPDATE tasks SET "
                  << "title='" << escapeString(task.getTitle()) << "', "
                  << "description='" << escapeString(task.getDescription()) << "', "
                  << "priority='" << priorityToString(task.getPriority()) << "', "
                  << "status='" << statusToString(task.getStatus()) << "', ";
            
            if (task.getDueDate().empty()) {
                query << "due_date=NULL, ";
            } else {
                query << "due_date='" << task.getDueDate() << "', ";
            }
            
            query << "assigned_to='" << escapeString(task.getAssignedTo()) << "', "
                  << "tags='" << tagsToString(task.getTags()) << "' "
                  << "WHERE id=" << task.getId();
            
            db->executeQuery(query.str());
            
            Task updatedTask = task;
            updatedTask.setUpdatedAt(getCurrentTimestamp());
            
            return updatedTask;
        }
    }
    
    std::vector<Task> findAll() {
        std::string query = "SELECT * FROM tasks ORDER BY created_at DESC";
        json results = db->executeQuery(query);
        
        std::vector<Task> tasks;
        for (const auto& row : results) {
            tasks.push_back(rowToTask(row));
        }
        
        return tasks;
    }
    
    std::optional<Task> findById(long id) {
        std::ostringstream query;
        query << "SELECT * FROM tasks WHERE id=" << id;
        
        json results = db->executeQuery(query.str());
        
        if (results.empty()) {
            return std::nullopt;
        }
        
        return rowToTask(results[0]);
    }
    
    std::vector<Task> findByStatus(const std::string& status) {
        std::ostringstream query;
        query << "SELECT * FROM tasks WHERE status='" << status << "' ORDER BY created_at DESC";
        
        json results = db->executeQuery(query.str());
        
        std::vector<Task> tasks;
        for (const auto& row : results) {
            tasks.push_back(rowToTask(row));
        }
        
        return tasks;
    }
    
    std::vector<Task> findByPriority(const std::string& priority) {
        std::ostringstream query;
        query << "SELECT * FROM tasks WHERE priority='" << priority << "' ORDER BY created_at DESC";
        
        json results = db->executeQuery(query.str());
        
        std::vector<Task> tasks;
        for (const auto& row : results) {
            tasks.push_back(rowToTask(row));
        }
        
        return tasks;
    }
    
    std::vector<Task> findByAssignedTo(const std::string& assignedTo) {
        std::ostringstream query;
        query << "SELECT * FROM tasks WHERE assigned_to='" << escapeString(assignedTo) 
              << "' ORDER BY created_at DESC";
        
        json results = db->executeQuery(query.str());
        
        std::vector<Task> tasks;
        for (const auto& row : results) {
            tasks.push_back(rowToTask(row));
        }
        
        return tasks;
    }
    
    bool deleteById(long id) {
        std::ostringstream query;
        query << "DELETE FROM tasks WHERE id=" << id;
        
        json result = db->executeQuery(query.str());
        return result["affectedRows"].get<int>() > 0;
    }
    
    long count() {
        std::string query = "SELECT COUNT(*) as count FROM tasks";
        json result = db->executeQuery(query);
        
        if (!result.empty()) {
            return std::stol(result[0]["count"].get<std::string>());
        }
        
        return 0;
    }
    
private:
    Task rowToTask(const json& row) {
        Task task;
        
        if (!row["id"].is_null())
            task.setId(std::stol(row["id"].get<std::string>()));
        
        if (!row["title"].is_null())
            task.setTitle(row["title"]);
        
        if (!row["description"].is_null())
            task.setDescription(row["description"]);
        
        if (!row["priority"].is_null())
            task.setPriority(stringToPriority(row["priority"]));
        
        if (!row["status"].is_null())
            task.setStatus(stringToStatus(row["status"]));
        
        if (!row["created_at"].is_null())
            task.setCreatedAt(row["created_at"]);
        
        if (!row["updated_at"].is_null())
            task.setUpdatedAt(row["updated_at"]);
        
        if (!row["due_date"].is_null())
            task.setDueDate(row["due_date"]);
        
        if (!row["assigned_to"].is_null())
            task.setAssignedTo(row["assigned_to"]);
        
        if (!row["tags"].is_null() && !row["tags"].get<std::string>().empty())
            task.setTags(stringToTags(row["tags"]));
        
        return task;
    }
    
    std::string escapeString(const std::string& str) {
        std::string escaped;
        for (char c : str) {
            if (c == '\'') escaped += "''";
            else escaped += c;
        }
        return escaped;
    }
    
    std::string priorityToString(Priority p) {
        switch (p) {
            case Priority::LOW: return "LOW";
            case Priority::MEDIUM: return "MEDIUM";
            case Priority::HIGH: return "HIGH";
            case Priority::URGENT: return "URGENT";
            default: return "MEDIUM";
        }
    }
    
    std::string statusToString(TaskStatus s) {
        switch (s) {
            case TaskStatus::TODO: return "TODO";
            case TaskStatus::IN_PROGRESS: return "IN_PROGRESS";
            case TaskStatus::COMPLETED: return "COMPLETED";
            case TaskStatus::CANCELLED: return "CANCELLED";
            default: return "TODO";
        }
    }
    
    Priority stringToPriority(const std::string& s) {
        if (s == "LOW") return Priority::LOW;
        if (s == "HIGH") return Priority::HIGH;
        if (s == "URGENT") return Priority::URGENT;
        return Priority::MEDIUM;
    }
    
    TaskStatus stringToStatus(const std::string& s) {
        if (s == "IN_PROGRESS") return TaskStatus::IN_PROGRESS;
        if (s == "COMPLETED") return TaskStatus::COMPLETED;
        if (s == "CANCELLED") return TaskStatus::CANCELLED;
        return TaskStatus::TODO;
    }
    
    std::string tagsToString(const std::vector<std::string>& tags) {
        std::ostringstream oss;
        for (size_t i = 0; i < tags.size(); i++) {
            if (i > 0) oss << ",";
            oss << tags[i];
        }
        return oss.str();
    }
    
    std::vector<std::string> stringToTags(const std::string& str) {
        std::vector<std::string> tags;
        std::istringstream iss(str);
        std::string tag;
        
        while (std::getline(iss, tag, ',')) {
            if (!tag.empty()) {
                tags.push_back(tag);
            }
        }
        
        return tags;
    }
    
    std::string getCurrentTimestamp() {
        auto now = std::time(nullptr);
        std::ostringstream oss;
        oss << std::put_time(std::localtime(&now), "%d/%m/%Y %H:%M:%S");
        return oss.str();
    }
};

// ============================================================================
// CONTROLLER (Similar to Spring REST Controller)
// ============================================================================

/**
 * Task REST controller
 */
class TaskController : public RestController {
private:
    std::shared_ptr<TaskRepository> taskRepository;
    
public:
    TaskController(std::shared_ptr<DatabaseConnection> db)
        : RestController(db) {
        taskRepository = std::make_shared<TaskRepository>(db);
    }
    
    // GET /api/tasks - Get all tasks
    HttpResponse getAllTasks(const HttpRequest& request) {
        try {
            auto tasks = taskRepository->findAll();
            
            json tasksJson = json::array();
            for (const auto& task : tasks) {
                tasksJson.push_back(task.toJson());
            }
            
            return ok({
                {"tasks", tasksJson},
                {"count", tasks.size()}
            });
        } catch (const std::exception& e) {
            return internalServerError(e.what());
        }
    }
    
    // GET /api/tasks/{id} - Get task by ID
    HttpResponse getTaskById(const HttpRequest& request) {
        try {
            long id = std::stol(request.getPathVariable("id"));
            auto taskOpt = taskRepository->findById(id);
            
            if (!taskOpt) {
                return notFound("Task not found with id: " + std::to_string(id));
            }
            
            return ok(taskOpt->toJson());
        } catch (const std::exception& e) {
            return internalServerError(e.what());
        }
    }
    
    // POST /api/tasks - Create new task
    HttpResponse createTask(const HttpRequest& request) {
        try {
            json body = request.getBody();
            
            // Validation
            if (!body.contains("title") || body["title"].get<std::string>().empty()) {
                return badRequest("Title is required");
            }
            
            Task task = Task::fromJson(body);
            Task savedTask = taskRepository->save(task);
            
            return created(savedTask.toJson());
        } catch (const std::exception& e) {
            return internalServerError(e.what());
        }
    }
    
    // PUT /api/tasks/{id} - Update task
    HttpResponse updateTask(const HttpRequest& request) {
        try {
            long id = std::stol(request.getPathVariable("id"));
            auto existingTaskOpt = taskRepository->findById(id);
            
            if (!existingTaskOpt) {
                return notFound("Task not found with id: " + std::to_string(id));
            }
            
            json body = request.getBody();
            Task task = Task::fromJson(body);
            task.setId(id);
            
            Task updatedTask = taskRepository->save(task);
            
            return ok(updatedTask.toJson());
        } catch (const std::exception& e) {
            return internalServerError(e.what());
        }
    }
    
    // DELETE /api/tasks/{id} - Delete task
    HttpResponse deleteTask(const HttpRequest& request) {
        try {
            long id = std::stol(request.getPathVariable("id"));
            
            if (!taskRepository->deleteById(id)) {
                return notFound("Task not found with id: " + std::to_string(id));
            }
            
            return ok({{"message", "Task deleted successfully"}});
        } catch (const std::exception& e) {
            return internalServerError(e.what());
        }
    }
    
    // GET /api/tasks/search - Search tasks
    HttpResponse searchTasks(const HttpRequest& request) {
        try {
            std::string status = request.getQueryParam("status");
            std::string priority = request.getQueryParam("priority");
            std::string assignedTo = request.getQueryParam("assignedTo");
            
            std::vector<Task> tasks;
            
            if (!status.empty()) {
                tasks = taskRepository->findByStatus(status);
            } else if (!priority.empty()) {
                tasks = taskRepository->findByPriority(priority);
            } else if (!assignedTo.empty()) {
                tasks = taskRepository->findByAssignedTo(assignedTo);
            } else {
                tasks = taskRepository->findAll();
            }
            
            json tasksJson = json::array();
            for (const auto& task : tasks) {
                tasksJson.push_back(task.toJson());
            }
            
            return ok({
                {"tasks", tasksJson},
                {"count", tasks.size()}
            });
        } catch (const std::exception& e) {
            return internalServerError(e.what());
        }
    }
    
    // GET /api/tasks/stats - Get statistics
    HttpResponse getStatistics(const HttpRequest& request) {
        try {
            long totalTasks = taskRepository->count();
            auto todoTasks = taskRepository->findByStatus("TODO");
            auto inProgressTasks = taskRepository->findByStatus("IN_PROGRESS");
            auto completedTasks = taskRepository->findByStatus("COMPLETED");
            
            return ok({
                {"totalTasks", totalTasks},
                {"todo", todoTasks.size()},
                {"inProgress", inProgressTasks.size()},
                {"completed", completedTasks.size()}
            });
        } catch (const std::exception& e) {
            return internalServerError(e.what());
        }
    }
};

// ============================================================================
// MAIN APPLICATION
// ============================================================================

int main() {
    try {
        // Create application
        MichaelBootApplication app(8080);
        
        // Configure database (UK settings)
        app.configureDatabase("localhost", "root", "password", "michaelboot_db");
        
        // Create controller
        auto taskController = std::make_shared<TaskController>(app.getDatabase());
        
        // Register routes
        app.addRoute(HttpMethod::GET, "/api/tasks",
            [taskController](const HttpRequest& req) {
                return taskController->getAllTasks(req);
            });
        
        app.addRoute(HttpMethod::GET, "/api/tasks/{id}",
            [taskController](const HttpRequest& req) {
                return taskController->getTaskById(req);
            });
        
        app.addRoute(HttpMethod::POST, "/api/tasks",
            [taskController](const HttpRequest& req) {
                return taskController->createTask(req);
            });
        
        app.addRoute(HttpMethod::PUT, "/api/tasks/{id}",
            [taskController](const HttpRequest& req) {
                return taskController->updateTask(req);
            });
        
        app.addRoute(HttpMethod::DELETE, "/api/tasks/{id}",
            [taskController](const HttpRequest& req) {
                return taskController->deleteTask(req);
            });
        
        app.addRoute(HttpMethod::GET, "/api/tasks/search",
            [taskController](const HttpRequest& req) {
                return taskController->searchTasks(req);
            });
        
        app.addRoute(HttpMethod::GET, "/api/tasks/stats",
            [taskController](const HttpRequest& req) {
                return taskController->getStatistics(req);
            });
        
        // Run application
        app.run();
        
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "❌ Fatal error: " << e.what() << std::endl;
        return 1;
    }
}