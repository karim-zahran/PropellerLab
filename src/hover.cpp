// PropellerLab | C++17 | static hover of one isolated two-blade rotor.
#include <algorithm>
#include <array>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

namespace fs = std::filesystem;
constexpr double pi = 3.14159265358979323846;
constexpr double inch_m = 0.0254;
constexpr double radius_m = 5.0 * inch_m;
constexpr double air_density = 1.225;  // kg/m^3
constexpr int blades = 2;
constexpr int slices_per_interval = 16;

struct Station { double radius_in, chord_in, twist_deg; };
// Radius, chord and twist are selected from APC's 10x4.5 MR geometry.
// The zero-chord tip is an assumed closure. The inner 0.8 inches are unloaded.
constexpr std::array<Station, 9> stations = {{
    {0.8000, 0.7352, 34.2651}, {1.1469, 0.9496, 31.9834},
    {1.8141, 1.1159, 21.5434}, {2.4814, 1.0501, 16.0997},
    {3.1486, 0.9158, 12.8147}, {3.8159, 0.7294, 10.6301},
    {4.4831, 0.5037, 9.0766},  {4.7444, 0.4067, 8.5844},
    {5.0000, 0.0000, 8.2000}
}};
struct Variant { const char* name; double tip_scale; };
constexpr std::array<Variant, 3> variants = {{
    {"Narrow", 0.90}, {"Reference", 1.00}, {"Wide", 1.10}
}};
struct Section { double radius, chord, angle; };  // metres, metres, radians

Section section_at(size_t i, double f, double scale, double start) {
    const auto& a = stations[i];
    const auto& b = stations[i + 1];
    double r = (a.radius_in + f * (b.radius_in - a.radius_in)) * inch_m;
    double chord = (a.chord_in + f * (b.chord_in - a.chord_in)) * inch_m;
    double ramp = std::clamp((r / radius_m - start) / (1 - start), 0.0, 1.0);
    chord *= 1 + (scale - 1) * ramp;
    double angle = (a.twist_deg + f * (b.twist_deg - a.twist_deg)) * pi / 180;
    return {r, chord, angle};
}

struct Loads { double thrust = 0, torque = 0; };
Loads integrate(double omega, double inflow, double scale, double start) {
    Loads sum;
    for (size_t i = 0; i + 1 < stations.size(); ++i) {
        double dr = (stations[i+1].radius_in - stations[i].radius_in)
                  * inch_m / slices_per_interval;
        for (int j = 0; j < slices_per_interval; ++j) {
            auto s = section_at(i, (j + 0.5) / slices_per_interval, scale, start);
            double tangential = omega * s.radius;
            double phi = std::atan2(inflow, tangential);
            double cl = std::clamp(2*pi*(s.angle - phi), -1.1, 1.1);
            double cd = 0.018 + 0.025*cl*cl;  // illustrative section polar
            double q = 0.5 * air_density * (tangential*tangential + inflow*inflow);
            double strip_force = blades * q * s.chord * dr;
            sum.thrust += strip_force * (cl*std::cos(phi) - cd*std::sin(phi));
            sum.torque += strip_force * s.radius * (cl*std::sin(phi) + cd*std::cos(phi));
        }
    }
    return sum;
}

struct OperatingPoint { double thrust, rpm, torque, power; };
OperatingPoint solve(double target, double scale, double start) {
    double disk_area = pi * radius_m * radius_m;
    double inflow = std::sqrt(target / (2 * air_density * disk_area));
    double low = 0, high = 50 * inflow / radius_m;
    auto upper = integrate(high, inflow, scale, start);
    if (!std::isfinite(upper.thrust) || upper.thrust < target)
        throw std::runtime_error("RPM search could not bracket this thrust.");
    for (int i = 0; i < 60; ++i) {
        double mid = (low + high) / 2;
        if (integrate(mid, inflow, scale, start).thrust < target) low = mid;
        else high = mid;
    }
    double omega = (low + high) / 2;
    auto loads = integrate(omega, inflow, scale, start);
    double power = omega * loads.torque;
    if (!std::isfinite(power) || power <= 0)
        throw std::runtime_error("Power is outside the model's numerical range.");
    return {loads.thrust, omega * 30 / pi, loads.torque, power};
}

std::ofstream csv(const fs::path& path) {
    std::ofstream file;
    file.exceptions(std::ios::failbit | std::ios::badbit);
    file.open(path);
    file << std::fixed << std::setprecision(8);
    return file;
}

// Export blade sections using the very same chord/twist interpolation as the solver.
// NACA 0012 symmetric display section with a closed trailing edge, quarter-chord axis.
void write_sections(const fs::path& dir, Variant v, double start) {
    auto out = csv(dir / (std::string(v.name) + "_sections.csv"));
    out << "section,point,x_mm,y_mm,z_mm\n";
    int section_id = 0;
    for (size_t i = 0; i + 1 < stations.size(); ++i) {
        // Include each station and its midpoint, through the final tip interval.
        for (double fraction : {0.0, 0.5}) {
            auto s = section_at(i, fraction, v.tip_scale, start);
            double c = s.chord * 1000;
            for (int k = 0; k <= 80; ++k) {
                double x = (1 + std::cos(k*pi/40)) / 2;
                double half_thickness = 0.6 * (0.2969*std::sqrt(x) - 0.126*x
                    - 0.3516*x*x + 0.2843*x*x*x - 0.1036*x*x*x*x);
                double z = (k < 40 ? 1 : -1) * half_thickness;
                double y_mm = c*((x-0.25)*std::cos(s.angle) - z*std::sin(s.angle));
                double z_mm = c*((x-0.25)*std::sin(s.angle) + z*std::cos(s.angle));
                out << section_id << ',' << k << ',' << s.radius*1000 << ','
                    << y_mm << ',' << z_mm << '\n';
            }
            ++section_id;
        }
    }
    // The CAD loft ends at this vertex.
    out << section_id << ",0," << radius_m*1000 << ",0,0\n";
    out.close();
}

// Bench measurements for the same commercial propeller. See README for sources.
struct BenchPoint {const char* run; double thrust_gf, rpm;};
constexpr std::array<BenchPoint, 4> bench = {{
    {"14.8V_40pct",323.8,4708}, {"14.8V_50pct",467.4,5626},
    {"14.8V_60pct",632.4,6508}, {"11.1V_full",875.0,7536}
}};

void run(double target, double start, const fs::path& dir) {
    fs::create_directories(dir);
    auto results = csv(dir/"comparison.csv");
    results << "design,tip_scale,start_fraction,target_N,thrust_N,rpm,torque_Nm,shaft_W\n";
    std::cout << std::fixed << std::setprecision(2)
        << "Target " << target << " N per rotor | Diameter 254 mm\n"
        << "Design      Thrust N     RPM    Torque Nm   Shaft W\n";
    for (auto v : variants) {
        auto op = solve(target, v.tip_scale, start);
        results << v.name << ',' << v.tip_scale << ',' << start << ',' << target << ','
                << op.thrust << ',' << op.rpm << ',' << op.torque << ',' << op.power << '\n';
        std::cout << std::left << std::setw(11) << v.name << std::right
                  << std::setprecision(2) << std::setw(8) << op.thrust
                  << std::setprecision(0) << std::setw(8) << op.rpm
                  << std::setprecision(4) << std::setw(13) << op.torque
                  << std::setprecision(2) << std::setw(10) << op.power << '\n';
        write_sections(dir, v, start);
    }
    results.close();
    auto checks = csv(dir/"bench.csv");
    checks << "run,thrust_gf,thrust_N,bench_rpm,model_rpm,rpm_error_pct\n";
    for (auto b : bench) {
        double t = b.thrust_gf * 0.00980665;
        auto op = solve(t, 1.0, start);
        checks << b.run << ',' << b.thrust_gf << ',' << t << ',' << b.rpm << ','
               << op.rpm << ',' << 100*(op.rpm/b.rpm-1) << '\n';
    }
    checks.close();
    std::cout << "Saved results and blade sections to " << dir.string() << '\n';
}

double number(const std::string& text) {
    size_t end;
    double n = std::stod(text, &end);
    if (end != text.size() || !std::isfinite(n))
        throw std::invalid_argument("Use a finite decimal number.");
    return n;
}

int main(int argc, char** argv) {
    try {
        double thrust = 4.80, start = 0.70;
        fs::path dir = "output";
        for (int i = 1; i < argc; ++i) {
            std::string arg = argv[i];
            if (arg == "--help" || arg == "-h") {
                std::cout << "hover [--thrust NEWTONS] [--tip-start FRACTION] [--out DIRECTORY]\n"
                          << "Defaults: 4.80 N, start at 0.70 of radius, output directory 'output'.\n";
                return 0;
            }
            if (i+1 >= argc) throw std::invalid_argument("Missing value for " + arg);
            std::string value = argv[++i];
            if (arg == "--thrust") thrust = number(value);
            else if (arg == "--tip-start") start = number(value);
            else if (arg == "--out") dir = value;
            else throw std::invalid_argument("Unknown option " + arg);
        }
        if (thrust <= 0 || start < 0 || start >= 1 || dir.empty())
            throw std::invalid_argument("Thrust must be positive. Tip start must be in [0,1). Supply an output directory.");
        run(thrust, start, dir);
    } catch (const std::exception& e) {
        std::cerr << "hover: " << e.what() << '\n';
        return 1;
    }
}
