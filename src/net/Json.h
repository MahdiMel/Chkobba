#pragma once
#include <string>
#include <utility>
#include <vector>

// Mini bibliotheque JSON (aucune dependance) : suffisante pour le protocole du jeu.
class Json {
public:
    enum class Type { Null, Bool, Number, String, Array, Object };

    Json() = default;
    Json(bool b) : type_(Type::Bool), bool_(b) {}
    Json(int n) : type_(Type::Number), num_(n) {}
    Json(double n) : type_(Type::Number), num_(n) {}
    Json(const char* s) : type_(Type::String), str_(s) {}
    Json(std::string s) : type_(Type::String), str_(std::move(s)) {}

    static Json array() { Json j; j.type_ = Type::Array; return j; }
    static Json object() { Json j; j.type_ = Type::Object; return j; }

    Json& set(const std::string& key, Json v);  // objet
    Json& push(Json v);                         // tableau

    Type type() const { return type_; }
    bool isObject() const { return type_ == Type::Object; }
    bool isArray() const { return type_ == Type::Array; }
    bool isString() const { return type_ == Type::String; }
    bool isNumber() const { return type_ == Type::Number; }

    // Acces tolerants : renvoient une valeur par defaut si le type/la cle ne correspond pas.
    const Json& get(const std::string& key) const;
    const Json& at(size_t i) const;
    size_t size() const;
    const std::string& str() const { return str_; }
    int integer(int def = 0) const { return type_ == Type::Number ? static_cast<int>(num_) : def; }
    bool boolean(bool def = false) const { return type_ == Type::Bool ? bool_ : def; }

    std::string dump() const;
    static bool parse(const std::string& text, Json& out);  // false si invalide

private:
    Type type_ = Type::Null;
    bool bool_ = false;
    double num_ = 0;
    std::string str_;
    std::vector<Json> arr_;
    std::vector<std::pair<std::string, Json>> obj_;
};
