#ifndef GLIBUTIL_H
#define GLIBUTIL_H

#include <functional>
#include <memory>

#include <glib-object.h>

// Owning pointer for GObject references.
struct ObjectUnref {
    void operator()(gpointer object) const { g_object_unref(object); }
};
template <class T>
using ObjectPtr = std::unique_ptr<T, ObjectUnref>;

// Connects a C++ callable to a GObject signal. The callable receives the signal's own arguments
// (the emitter first); Sig is the signature, e.g. Signal<void(GtkWidget*)>.
template <class Sig>
struct Signal;

template <class R, class... A>
struct Signal<R(A...)> {
    using Fn = std::function<R(A...)>;

    static R call(A... args, gpointer data) { return (*static_cast<Fn*>(data))(args...); }

    static void connect(gpointer object, const char* name, Fn fn)
    {
        g_signal_connect_data(object, name, G_CALLBACK(call), new Fn(std::move(fn)),
            [](gpointer data, GClosure*) { delete static_cast<Fn*>(data); }, static_cast<GConnectFlags>(0));
    }
};

#endif // GLIBUTIL_H
