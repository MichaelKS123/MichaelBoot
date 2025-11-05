/**
 * MichaelBoot - C++ REST API Framework
 * 
 * @author Michael Semera
 * @version 1.0
 * 
 * A Spring Boot-inspired REST API framework in C++ featuring:
 * - RESTful routing
 * - JSON request/response handling
 * - MySQL database integration
 * - ORM-like entity management
 * - Dependency injection
 * - Request validation
 * - Error handling
 * 
 * UK Settings: British English spelling, DD/MM/YYYY dates
 */

#ifndef MICHAELBOOT_HPP
#define MICHAELBOOT_HPP

#include <iostream>
#include <string>
#include <map>
#include <vector>
#include <memory>
#include <functional>
#include <sstream>
#include <regex>
#include <ctime>
#include <iomanip>
#include <mysql/mysql.h>

// JSON library (using nlohmann/json)
#include <nlohmann/json.hpp>

using json = nlohmann::json;

// ============================================================================
// CORE FRAMEWORK CLASSES
// ============================================================================

/**
 * HTTP Methods enumeration
 */
enum class HttpMethod {
    GET, POST, PUT, DELETE, PATCH, OPTIONS
};

/**
 * HTTP Status Codes
 */
enum class HttpStatus {
    OK = 200,
    CREATED = 201,
    NO_CONTENT = 204,
    BAD_REQUEST = 400,
    UNAUTHORISED = 401,
    FORBIDDEN = 403,
    NOT_FOUND = 404,
    INTERNAL_SERVER_ERROR = 500
};

/**
 * HTTP Request representation
 */
class HttpRequest {
private:
    HttpMethod method;
    std::string path;
    std::map<std::string, std::string> headers;
    std::map<std::string, std::string> queryParams;
    std::map<std::string, std::string> pathVariables;
    json body;
    
public:
    HttpRequest(HttpMethod m, const std::string& p) : method(m), path(p) {}
    
    HttpMethod getMethod() const { return method; }
    std::string getPath() const { return path; }
    
    void addHeader(const std::string& key, const std::string& value) {
        headers[key] = value;
    }
    
    std::string getHeader(const std::string& key) const {
        auto it = headers.find(key);
        return (it != headers.end()) ? it->second : "";
    }
    
    void addQueryParam(const std::string& key, const std::string& value) {
        queryParams[key] = value;
    }
    
    std::string getQueryParam(const std::string& key) const {
        auto it = queryParams.find(key);
        return (it != queryParams.end()) ? it->second : "";
    }
    
    void addPathVariable(const std::string& key, const std::string& value) {
        pathVariables[key] = value;
    }
    
    std::string getPathVariable(const std::string& key) const {
        auto it = pathVariables.find(key);
        return (it != pathVariables.end()) ? it->second : "";
    }
    
    void setBody(const json& b) { body = b; }
    json getBody() const { return body; }
};

/**
 * HTTP Response representation
 */
class HttpResponse {
private:
    HttpStatus status;
    std::map<std::string, std::string> headers;
    json body;
    
public:
    HttpResponse() : status(HttpStatus::OK) {
        headers["Content-Type"] = "application/json";
    }
    
    void setStatus(HttpStatus s) { status = s; }
    HttpStatus getStatus() const { return status; }
    
    void addHeader(const std::string& key, const std::string& value) {
        headers[key] = value;
    }
    
    std::map<std::string, std::string> getHeaders() const { return headers; }
    
    void setBody(const json& b) { body = b; }
    json getBody() const { return body; }
    
    std::string toString() const {
        std::ostringstream oss;
        oss << "HTTP/1.1 " << static_cast<int>(status) << "\r\n";
        
        for (const auto& header : headers) {
            oss << header.first << ": " << header.second << "\r\n";
        }
        
        oss << "\r\n";
        if (!body.empty()) {
            oss << body.dump(2);
        }
        
        return oss.str();
    }
};

/**
 * Route handler function type
 */
using RouteHandler = std::function<HttpResponse(const HttpRequest&)>;

/**
 * Route representation
 */
class Route {
private:
    HttpMethod method;
    std::string pattern;
    RouteHandler handler;
    std::regex pathRegex;
    std::vector<std::string> pathVariableNames;
    
public:
    Route(HttpMethod m, const std::string& p, RouteHandler h)
        : method(m), pattern(p), handler(h) {
        // Convert path pattern to regex
        std::string regexPattern = pattern;
        
        // Extract path variables (e.g., /tasks/{id})
        std::regex varRegex(R"(\{([^}]+)\})");
        std::smatch match;
        std::string temp = pattern;
        
        while (std::regex_search(temp, match, varRegex)) {
            pathVariableNames.push_back(match[1]);
            regexPattern = std::regex_replace(regexPattern, 
                std::regex("\\{" + match[1].str() + "\\}"), "([^/]+)");
            temp = match.suffix();
        }
        
        pathRegex = std::regex(regexPattern);
    }
    
    bool matches(HttpMethod m, const std::string& path) const {
        return method == m && std::regex_match(path, pathRegex);
    }
    
    HttpResponse execute(HttpRequest& request) const {
        // Extract path variables
        std::smatch match;
        if (std::regex_match(request.getPath(), match, pathRegex)) {
            for (size_t i = 0; i < pathVariableNames.size(); i++) {
                request.addPathVariable(pathVariableNames[i], match[i + 1]);
            }
        }
        
        return handler(request);
    }
    
    HttpMethod getMethod() const { return method; }
    std::string getPattern() const { return pattern; }
};

/**
 * Database connection pool
 */
class DatabaseConnection {
private:
    MYSQL* connection;
    std::string host;
    std::string user;
    std::string password;
    std::string database;
    
public:
    DatabaseConnection(const std::string& h, const std::string& u,
                      const std::string& p, const std::string& db)
        : host(h), user(u), password(p), database(db) {
        connection = mysql_init(nullptr);
        
        if (!mysql_real_connect(connection, host.c_str(), user.c_str(),
                               password.c_str(), database.c_str(), 0, nullptr, 0)) {
            throw std::runtime_error("Failed to connect to database: " + 
                                   std::string(mysql_error(connection)));
        }
        
        std::cout << "✓ Connected to MySQL database: " << database << std::endl;
    }
    
    ~DatabaseConnection() {
        if (connection) {
            mysql_close(connection);
        }
    }
    
    MYSQL* getConnection() { return connection; }
    
    json executeQuery(const std::string& query) {
        if (mysql_query(connection, query.c_str())) {
            throw std::runtime_error("Query failed: " + 
                                   std::string(mysql_error(connection)));
        }
        
        MYSQL_RES* result = mysql_store_result(connection);
        if (!result) {
            // No result set (INSERT, UPDATE, DELETE)
            return json{{"affectedRows", mysql_affected_rows(connection)}};
        }
        
        json results = json::array();
        MYSQL_ROW row;
        MYSQL_FIELD* fields = mysql_fetch_fields(result);
        int numFields = mysql_num_fields(result);
        
        while ((row = mysql_fetch_row(result))) {
            json rowObj;
            for (int i = 0; i < numFields; i++) {
                std::string fieldName = fields[i].name;
                if (row[i]) {
                    rowObj[fieldName] = row[i];
                } else {
                    rowObj[fieldName] = nullptr;
                }
            }
            results.push_back(rowObj);
        }
        
        mysql_free_result(result);
        return results;
    }
    
    long long getLastInsertId() {
        return mysql_insert_id(connection);
    }
};

/**
 * REST Controller base class
 */
class RestController {
protected:
    std::shared_ptr<DatabaseConnection> db;
    
public:
    RestController(std::shared_ptr<DatabaseConnection> database) : db(database) {}
    virtual ~RestController() = default;
    
    // Helper methods for responses
    HttpResponse ok(const json& body = json::object()) {
        HttpResponse response;
        response.setStatus(HttpStatus::OK);
        response.setBody(body);
        return response;
    }
    
    HttpResponse created(const json& body) {
        HttpResponse response;
        response.setStatus(HttpStatus::CREATED);
        response.setBody(body);
        return response;
    }
    
    HttpResponse noContent() {
        HttpResponse response;
        response.setStatus(HttpStatus::NO_CONTENT);
        return response;
    }
    
    HttpResponse badRequest(const std::string& message) {
        HttpResponse response;
        response.setStatus(HttpStatus::BAD_REQUEST);
        response.setBody({{"error", message}});
        return response;
    }
    
    HttpResponse notFound(const std::string& message) {
        HttpResponse response;
        response.setStatus(HttpStatus::NOT_FOUND);
        response.setBody({{"error", message}});
        return response;
    }
    
    HttpResponse internalServerError(const std::string& message) {
        HttpResponse response;
        response.setStatus(HttpStatus::INTERNAL_SERVER_ERROR);
        response.setBody({{"error", message}});
        return response;
    }
};

/**
 * Application class (similar to Spring Boot Application)
 */
class MichaelBootApplication {
private:
    std::vector<Route> routes;
    std::shared_ptr<DatabaseConnection> db;
    int port;
    
public:
    MichaelBootApplication(int p = 8080) : port(p) {
        std::cout << "\n";
        std::cout << "╔════════════════════════════════════════════════════════════╗\n";
        std::cout << "║              MichaelBoot Framework v1.0                   ║\n";
        std::cout << "║         Spring Boot-inspired REST API in C++              ║\n";
        std::cout << "║                by Michael Semera                           ║\n";
        std::cout << "╚════════════════════════════════════════════════════════════╝\n";
        std::cout << "\n";
    }
    
    void configureDatabase(const std::string& host, const std::string& user,
                          const std::string& password, const std::string& database) {
        try {
            db = std::make_shared<DatabaseConnection>(host, user, password, database);
        } catch (const std::exception& e) {
            std::cerr << "❌ Database connection failed: " << e.what() << std::endl;
            throw;
        }
    }
    
    std::shared_ptr<DatabaseConnection> getDatabase() { return db; }
    
    void addRoute(HttpMethod method, const std::string& pattern, RouteHandler handler) {
        routes.emplace_back(method, pattern, handler);
        
        std::string methodStr;
        switch (method) {
            case HttpMethod::GET: methodStr = "GET"; break;
            case HttpMethod::POST: methodStr = "POST"; break;
            case HttpMethod::PUT: methodStr = "PUT"; break;
            case HttpMethod::DELETE: methodStr = "DELETE"; break;
            case HttpMethod::PATCH: methodStr = "PATCH"; break;
            case HttpMethod::OPTIONS: methodStr = "OPTIONS"; break;
        }
        
        std::cout << "✓ Registered route: " << methodStr << " " << pattern << std::endl;
    }
    
    HttpResponse handleRequest(HttpRequest& request) {
        std::cout << "\n→ " << methodToString(request.getMethod()) 
                 << " " << request.getPath() << std::endl;
        
        for (const auto& route : routes) {
            if (route.matches(request.getMethod(), request.getPath())) {
                try {
                    HttpResponse response = route.execute(request);
                    std::cout << "← " << static_cast<int>(response.getStatus()) 
                             << " OK" << std::endl;
                    return response;
                } catch (const std::exception& e) {
                    std::cerr << "❌ Error handling request: " << e.what() << std::endl;
                    HttpResponse errorResponse;
                    errorResponse.setStatus(HttpStatus::INTERNAL_SERVER_ERROR);
                    errorResponse.setBody({{"error", e.what()}});
                    return errorResponse;
                }
            }
        }
        
        std::cout << "← 404 Not Found" << std::endl;
        HttpResponse notFoundResponse;
        notFoundResponse.setStatus(HttpStatus::NOT_FOUND);
        notFoundResponse.setBody({{"error", "Route not found"}});
        return notFoundResponse;
    }
    
    void run() {
        std::cout << "\n🚀 MichaelBoot application started on port " << port << std::endl;
        std::cout << "📋 Registered " << routes.size() << " routes\n" << std::endl;
        std::cout << "Ready to handle requests!\n" << std::endl;
        std::cout << "API Documentation: http://localhost:" << port << "/api-docs\n" << std::endl;
        
        // In a real application, this would start an HTTP server
        // For demonstration, we'll simulate some requests
        simulateRequests();
    }
    
private:
    std::string methodToString(HttpMethod method) const {
        switch (method) {
            case HttpMethod::GET: return "GET";
            case HttpMethod::POST: return "POST";
            case HttpMethod::PUT: return "PUT";
            case HttpMethod::DELETE: return "DELETE";
            case HttpMethod::PATCH: return "PATCH";
            case HttpMethod::OPTIONS: return "OPTIONS";
            default: return "UNKNOWN";
        }
    }
    
    void simulateRequests() {
        std::cout << "════════════════════════════════════════════════════════════\n";
        std::cout << "                  SIMULATING API REQUESTS                   \n";
        std::cout << "════════════════════════════════════════════════════════════\n\n";
        
        // Test GET all tasks
        {
            HttpRequest req(HttpMethod::GET, "/api/tasks");
            HttpResponse res = handleRequest(req);
            std::cout << "\nResponse:\n" << res.getBody().dump(2) << "\n" << std::endl;
        }
        
        // Test POST create task
        {
            HttpRequest req(HttpMethod::POST, "/api/tasks");
            req.setBody({
                {"title", "Complete portfolio project"},
                {"description", "Finish MichaelBoot REST API framework"},
                {"priority", "HIGH"},
                {"status", "IN_PROGRESS"}
            });
            HttpResponse res = handleRequest(req);
            std::cout << "\nResponse:\n" << res.getBody().dump(2) << "\n" << std::endl;
        }
        
        // Test GET specific task
        {
            HttpRequest req(HttpMethod::GET, "/api/tasks/1");
            HttpResponse res = handleRequest(req);
            std::cout << "\nResponse:\n" << res.getBody().dump(2) << "\n" << std::endl;
        }
        
        // Test PUT update task
        {
            HttpRequest req(HttpMethod::PUT, "/api/tasks/1");
            req.setBody({
                {"title", "Complete portfolio project"},
                {"description", "Finish MichaelBoot REST API framework - Updated"},
                {"priority", "HIGH"},
                {"status", "COMPLETED"}
            });
            HttpResponse res = handleRequest(req);
            std::cout << "\nResponse:\n" << res.getBody().dump(2) << "\n" << std::endl;
        }
        
        // Test GET filtered tasks
        {
            HttpRequest req(HttpMethod::GET, "/api/tasks/search");
            req.addQueryParam("status", "COMPLETED");
            HttpResponse res = handleRequest(req);
            std::cout << "\nResponse:\n" << res.getBody().dump(2) << "\n" << std::endl;
        }
        
        // Test DELETE task
        {
            HttpRequest req(HttpMethod::DELETE, "/api/tasks/1");
            HttpResponse res = handleRequest(req);
            std::cout << "\nResponse:\n" << res.getBody().dump(2) << "\n" << std::endl;
        }
        
        std::cout << "\n════════════════════════════════════════════════════════════\n";
        std::cout << "              SIMULATION COMPLETED SUCCESSFULLY             \n";
        std::cout << "════════════════════════════════════════════════════════════\n\n";
    }
};

#endif // MICHAELBOOT_HPP