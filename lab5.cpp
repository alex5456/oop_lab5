#include <iostream>
#include <vector>
#include <memory>
#include <string>
#include <stack>
#include <algorithm>

using namespace std;

// Структура для координат
struct Point
{
    int x;
    int y;
};

class Group;

// Базовий клас для всіх графічних елементів
class GraphicObject
{
protected:
    Point position;
    Group* parent;

public:
    GraphicObject(int x, int y)
        : position{ x, y }, parent(nullptr) {
    }

    virtual ~GraphicObject() = default;

    // Метод клонування для Prototype
    virtual shared_ptr<GraphicObject> clone() const = 0;

    // Перевірка попадання точки
    virtual bool containsPoint(int x, int y) const = 0;

    // Вивід інформації
    virtual void print(int depth = 0) const = 0;

    // Назва типу об'єкта
    virtual string getType() const = 0;

    // Збір елементів для обходу
    virtual void collect(vector<GraphicObject*>& items)
    {
        items.push_back(this);
    }

    Point getPosition() const
    {
        return position;
    }

    // Встановлення позиції
    void setPosition(int x, int y)
    {
        position.x = x;
        position.y = y;
    }

    void setParent(Group* p)
    {
        parent = p;
    }

    Group* getParent() const
    {
        return parent;
    }

    // Отримання глобальної позиції
    Point getGlobalPosition() const;
};

// Клас кола
class Circle : public GraphicObject
{
private:
    int radius;

public:
    Circle(int x, int y, int r)
        : GraphicObject(x, y), radius(r) {
    }

    // Перевірка попадання у коло
    bool containsPoint(int x, int y) const override
    {
        Point global = getGlobalPosition();

        int dx = x - global.x;
        int dy = y - global.y;

        return dx * dx + dy * dy <= radius * radius;
    }

    // Створення копії кола
    shared_ptr<GraphicObject> clone() const override
    {
        return make_shared<Circle>(*this);
    }

    // Вивід інформації про коло
    void print(int depth = 0) const override
    {
        for (int i = 0; i < depth; i++)
        {
            cout << "+";
        }

        cout << "Circle ("
            << position.x << ", "
            << position.y << ") R="
            << radius << endl;
    }

    string getType() const override
    {
        return "Circle";
    }
};

// Клас прямокутника
class Rectangle : public GraphicObject
{
private:
    int width;
    int height;

public:
    Rectangle(int x, int y, int w, int h)
        : GraphicObject(x, y),
        width(w),
        height(h) {
    }

    // Перевірка попадання у прямокутник
    bool containsPoint(int x, int y) const override
    {
        Point global = getGlobalPosition();

        return x >= global.x &&
            x <= global.x + width &&
            y >= global.y &&
            y <= global.y + height;
    }

    // Створення копії прямокутника
    shared_ptr<GraphicObject> clone() const override
    {
        return make_shared<Rectangle>(*this);
    }

    // Вивід інформації про прямокутник
    void print(int depth = 0) const override
    {
        for (int i = 0; i < depth; i++)
        {
            cout << "+";
        }

        cout << "Rectangle ("
            << position.x << ", "
            << position.y << ") "
            << width << "*"
            << height << endl;
    }

    string getType() const override
    {
        return "Rectangle";
    }
};

// Група
class Group : public GraphicObject
{
private:
    vector<shared_ptr<GraphicObject>> children;

public:
    Group(int x, int y)
        : GraphicObject(x, y) {
    }

    // Додавання дочірнього елемента
    void add(shared_ptr<GraphicObject> object)
    {
        object->setParent(this);
        children.push_back(object);
    }

    // Видалення дочірнього елемента
    void remove(shared_ptr<GraphicObject> object)
    {
        children.erase(
            std::remove(
                children.begin(),
                children.end(),
                object
            ),
            children.end()
        );
    }

    vector<shared_ptr<GraphicObject>>& getChildren()
    {
        return children;
    }

    // Перевірка попадання у групу
    bool containsPoint(int x, int y) const override
    {
        for (const auto& child : children)
        {
            if (child->containsPoint(x, y))
            {
                return true;
            }
        }

        return false;
    }

    // Глибоке копіювання групи
    shared_ptr<GraphicObject> clone() const override
    {
        auto newGroup =
            make_shared<Group>(
                position.x,
                position.y
            );

        for (const auto& child : children)
        {
            newGroup->add(child->clone());
        }

        return newGroup;
    }

    // Вивід структури групи
    void print(int depth = 0) const override
    {
        for (int i = 0; i < depth; i++)
        {
            cout << "+";
        }

        cout << "Group ("
            << position.x << ", "
            << position.y << ")"
            << endl;

        for (const auto& child : children)
        {
            child->print(depth + 1);
        }
    }

    // Рекурсивний збір усіх елементів
    void collect(vector<GraphicObject*>& items) override
    {
        items.push_back(this);

        for (auto& child : children)
        {
            child->collect(items);
        }
    }

    string getType() const override
    {
        return "Group";
    }
};

// Отримання глобальної позиції
Point GraphicObject::getGlobalPosition() const
{
    if (parent == nullptr)
    {
        return position;
    }

    Point parentPos =
        parent->getGlobalPosition();

    return {
        parentPos.x + position.x,
        parentPos.y + position.y
    };
}

// Інтерфейс команди
class Command
{
public:
    virtual ~Command() = default;

    virtual void execute() = 0;
    virtual void undo() = 0;
};

// Команда переміщення
class MoveCommand : public Command
{
private:
    shared_ptr<GraphicObject> object;

    Point oldPosition;
    Point newPosition;

public:
    MoveCommand(
        shared_ptr<GraphicObject> obj,
        int newX,
        int newY
    )
        : object(obj)
    {
        oldPosition = obj->getPosition();

        newPosition = {
            newX,
            newY
        };
    }

    // Виконання переміщення
    void execute() override
    {
        object->setPosition(
            newPosition.x,
            newPosition.y
        );
    }

    // Відміна переміщення
    void undo() override
    {
        object->setPosition(
            oldPosition.x,
            oldPosition.y
        );
    }
};

// Команда додавання
class AddCommand : public Command
{
private:
    vector<shared_ptr<GraphicObject>>& root;
    shared_ptr<GraphicObject> object;

public:
    AddCommand(
        vector<shared_ptr<GraphicObject>>& r,
        shared_ptr<GraphicObject> obj
    )
        : root(r), object(obj) {
    }

    // Виконання додавання
    void execute() override
    {
        root.push_back(object);
    }

    // Відміна додавання
    void undo() override
    {
        root.erase(
            std::remove(
                root.begin(),
                root.end(),
                object
            ),
            root.end()
        );
    }
};

// Команда видалення
class RemoveCommand : public Command
{
private:
    vector<shared_ptr<GraphicObject>>& root;
    shared_ptr<GraphicObject> object;

public:
    RemoveCommand(
        vector<shared_ptr<GraphicObject>>& r,
        shared_ptr<GraphicObject> obj
    )
        : root(r), object(obj) {
    }

    // Виконання видалення
    void execute() override
    {
        root.erase(
            std::remove(
                root.begin(),
                root.end(),
                object
            ),
            root.end()
        );
    }

    // Відновлення після видалення
    void undo() override
    {
        root.push_back(object);
    }
};

// Команда перенесення між групами
class TransferCommand : public Command
{
private:
    shared_ptr<GraphicObject> object;

    Group* oldParent;
    Group* newParent;

public:
    TransferCommand(
        shared_ptr<GraphicObject> obj,
        Group* target
    )
        : object(obj),
        newParent(target)
    {
        oldParent = obj->getParent();
    }

    // Виконання перенесення
    void execute() override
    {
        if (oldParent != nullptr)
        {
            oldParent->remove(object);
        }

        if (newParent != nullptr)
        {
            newParent->add(object);
        }
    }

    // Відміна перенесення
    void undo() override
    {
        if (newParent != nullptr)
        {
            newParent->remove(object);
        }

        if (oldParent != nullptr)
        {
            oldParent->add(object);
        }
    }
};

// Менеджер команд
class CommandManager
{
private:
    stack<shared_ptr<Command>> undoStack;
    stack<shared_ptr<Command>> redoStack;

public:
    // Виконання нової команди
    void executeCommand(shared_ptr<Command> command)
    {
        command->execute();

        undoStack.push(command);

        while (!redoStack.empty())
        {
            redoStack.pop();
        }
    }

    // Відміна останньої команди
    void undo()
    {
        if (undoStack.empty())
        {
            cout << "Nothing to undo"
                << endl;

            return;
        }

        auto command = undoStack.top();

        undoStack.pop();

        command->undo();

        redoStack.push(command);
    }

    // Повтор останньої команди
    void redo()
    {
        if (redoStack.empty())
        {
            cout << "Nothing to redo"
                << endl;

            return;
        }

        auto command = redoStack.top();

        redoStack.pop();

        command->execute();

        undoStack.push(command);
    }
};

// Фасад графічного редактора
class GraphicEditor
{
private:
    vector<shared_ptr<GraphicObject>> rootObjects;

public:
    vector<shared_ptr<GraphicObject>>& getRoot()
    {
        return rootObjects;
    }

    // Додавання елемента у корінь
    void addObject(shared_ptr<GraphicObject> object)
    {
        rootObjects.push_back(object);
    }

    // Видалення елемента з кореня
    void removeObject(shared_ptr<GraphicObject> object)
    {
        rootObjects.erase(
            std::remove(
                rootObjects.begin(),
                rootObjects.end(),
                object
            ),
            rootObjects.end()
        );
    }

    // Перенесення об'єкта у корінь
    void moveToRoot(
        shared_ptr<GraphicObject> object
    )
    {
        Group* parent =
            object->getParent();

        if (parent != nullptr)
        {
            parent->remove(object);

            object->setParent(nullptr);

            rootObjects.push_back(object);
        }
    }

    // Пошук найглибшого елемента
    GraphicObject* findDeepest(
        GraphicObject* current,
        int x,
        int y
    )
    {
        Group* group =
            dynamic_cast<Group*>(current);

        GraphicObject* deepest =
            current;

        if (group != nullptr)
        {
            for (auto& child :
                group->getChildren())
            {
                if (child->containsPoint(x, y))
                {
                    deepest =
                        findDeepest(
                            child.get(),
                            x,
                            y
                        );
                }
            }
        }

        return deepest;
    }

    // Пошук об'єкта за координатами
    GraphicObject* findByCoordinates(
        int x,
        int y
    )
    {
        for (auto& object :
            rootObjects)
        {
            if (object->containsPoint(x, y))
            {
                return findDeepest(
                    object.get(),
                    x,
                    y
                );
            }
        }

        return nullptr;
    }

    // Вивід структури документа
    void printStructure() const
    {
        cout << endl;
        cout << "Document structure:"
            << endl;

        for (const auto& object :
            rootObjects)
        {
            object->print();
        }

        cout << endl;
    }

    // Послідовний обхід елементів
    void iterateAll()
    {
        vector<GraphicObject*> items;

        for (auto& object :
            rootObjects)
        {
            object->collect(items);
        }

        cout << "Sequential traversal:"
            << endl;

        for (auto* item : items)
        {
            cout << item->getType()
                << endl;
        }

        cout << endl;
    }
};

int main()
{
    GraphicEditor editor;

    CommandManager history;

    // Створення основних елементів
    auto circle1 =
        make_shared<Circle>(
            10,
            10,
            5
        );

    auto rectangle1 =
        make_shared<Rectangle>(
            5,
            7,
            5,
            6
        );

    // Створення головної групи
    auto group1 =
        make_shared<Group>(
            2,
            2
        );

    auto rectangle2 =
        make_shared<Rectangle>(
            3,
            4,
            2,
            3
        );

    auto circle2 =
        make_shared<Circle>(
            1,
            5,
            2
        );

    // Створення вкладеної групи
    auto nestedGroup =
        make_shared<Group>(
            4,
            6
        );

    auto circle3 =
        make_shared<Circle>(
            0,
            1,
            3
        );

    nestedGroup->add(circle3);

    group1->add(rectangle2);
    group1->add(circle2);
    group1->add(nestedGroup);

    // Тест додавання об'єктів
    cout << "===== GRAPHICS ENGINE BACKEND TESTS =====\n\n";
    cout << "Test 1: Add objects" << endl;

    history.executeCommand(
        make_shared<AddCommand>(
            editor.getRoot(),
            circle1
        )
    );

    history.executeCommand(
        make_shared<AddCommand>(
            editor.getRoot(),
            rectangle1
        )
    );

    history.executeCommand(
        make_shared<AddCommand>(
            editor.getRoot(),
            group1
        )
    );

    editor.printStructure();

    // Тест пошуку за координатами
    cout << "Test 2: Search object\n\n";

    GraphicObject* found =
        editor.findByCoordinates(
            6,
            9
        );

    cout << "editor.findByCoordinates(6,9); \n";
    if (found != nullptr)
    {
        cout << "Found: " << found->getType() << "\n";
    }
    else
    {
        cout << "Object not found\n";
    }

    cout << "\n";

    // Тест копіювання групи
    cout << "Test 3: Copy group"
        << endl;

    auto copiedGroup =
        group1->clone();

    copiedGroup->setPosition(
        20,
        20
    );

    cout << "auto copiedGroup = group1->clone();\n";
    cout << "copiedGroup->setPosition(20,20); \n";
    editor.addObject(copiedGroup);

    editor.printStructure();

    // Тест переміщення
    cout << "Test 4: Move object"
        << endl;

    history.executeCommand(
        make_shared<MoveCommand>(
            circle1,
            30,
            30
        )
    );

    cout << "history.executeCommand(\n";
    cout << "make_shared<MoveCommand>(\n";
    cout << "circle1,30,30\n";
    cout << "));\n";
    editor.printStructure();

    // Тест undo
    cout << "Test 5: Undo move"
        << endl;

    history.undo();

    editor.printStructure();

    // Тест redo
    cout << "Test 6: Redo move"
        << endl;

    history.redo();

    editor.printStructure();

    // Тест перенесення між групами
    cout << "Test 7: Transfer object"
        << endl << endl;

    auto extraCircle =
        make_shared<Circle>(
            2,
            2,
            1
        );

    group1->add(extraCircle);

    history.executeCommand(
        make_shared<TransferCommand>(
            extraCircle,
            nestedGroup.get()
        )
    );

    cout << "Move extraCircle object from group1 to nestedGroup\n\n";
    cout << "auto extraCircle =\n";
    cout << "make_shared<Circle>(2,2,1);\n\n";

    cout << "group1->add(extraCircle);\n\n";


    cout << "history.executeCommand(\n";
    cout << "make_shared<TransferCommand>(\n";
    cout << "extraCircle, nestedGroup.get()\n";
    cout << "));\n";
    editor.printStructure();

    // Тест перенесення у корінь
    cout << "Test 8: Move to root"
        << endl;

    cout << "editor.moveToRoot(extraCircle);\n";
    editor.moveToRoot(extraCircle);

    editor.printStructure();

    // Тест видалення
    cout << "Test 9: Remove object"
        << endl;

    cout << "Remove rectangle1 object\n\n";
    cout << "history.executeCommand(\n";
    cout << "make_shared<RemoveCommand>(\n";
    cout << "editor.getRoot(), rectangle1\n";
    cout << "));\n";
    history.executeCommand(
        make_shared<RemoveCommand>(
            editor.getRoot(),
            rectangle1
        )
    );

    editor.printStructure();

    // Тест undo видалення
    cout << "Test 10: Undo remove"
        << endl;

    history.undo();

    editor.printStructure();

    // Тест послідовного обходу
    cout << "Test 11: Iterator"
        << endl << endl;

    editor.iterateAll();

    cout << "===== ALL TESTS FINISHED ====="
        << endl;

    return 0;
}