Name:           libdnf5-plugins-rhsm
Version:        0.1.3
Release:        %autorelease
Summary:        Libdnf5 plugins for Red Hat Subscription Management
License:        GPL-3.0-only
URL:            https://github.com/candlepin/rhsm-dnf5-plugins
Source0:        %{name}-%{version}.tar.gz

%bcond_with     clang
%bcond_without  tests
%bcond_without  productid_libdnf5_plugin
%bcond_without  rhsm_libdnf5_plugin
%bcond_without  release_dnf5_command

%if %{with clang}
BuildRequires:  clang
%else
BuildRequires:  gcc-c++ >= 10.1
%endif
BuildRequires:  cmake >= 3.21
BuildRequires:  pkgconfig(libcrypto)
BuildRequires:  pkgconfig(libdnf5)
BuildRequires:  pkgconfig(jsoncpp)
# Following packages are required for the release dnf5 command plugin
%if %{with release_dnf5_command}
BuildRequires:  dnf5-devel
BuildRequires:  pkgconfig(libdnf5-cli)
%endif
# libvarlink is required by the rhsm and release plugins
%if %{with rhsm_libdnf5_plugin} || %{with release_dnf5_command}
BuildRequires:  pkgconfig(libvarlink)
%endif
# uuid is only needed by the rhsm plugin
%if %{with rhsm_libdnf5_plugin}
BuildRequires:  pkgconfig(uuid)
%endif
%if %{with tests}
BuildRequires:  pkgconfig(gtest)
%endif

# The release command plugin is installed into the dnf5 plugin directory
# and registers the "release" command.
%if %{with release_dnf5_command}
Provides:       dnf5-command(release) = %{version}-%{release}
%endif

%description
This package provides libdnf5 plugins to interact with repositories
and subscriptions from the Red Hat entitlement platform; contains
rhsm and product-id plugins.

It also provides dnf5 command plugins for subscription management:
"dnf release" shows the release this system is currently locked to.

%prep
%autosetup -p1

%build
%cmake \
    -DWITH_TESTS=%{?with_tests:ON}%{!?with_tests:OFF} \
    \
    -DWITH_PLUGIN_PRODUCTID=%{?with_productid_libdnf5_plugin:ON}%{!?with_productid_libdnf5_plugin:OFF} \
    -DWITH_PLUGIN_RHSM=%{?with_rhsm_libdnf5_plugin:ON}%{!?with_rhsm_libdnf5_plugin:OFF} \
    -DWITH_PLUGIN_RELEASE=%{?with_release_dnf5_command:ON}%{!?with_release_dnf5_command:OFF}
%cmake_build

%install
%cmake_install
install -Dpm 0644 LICENSE %{buildroot}%{_licensedir}/%{name}/LICENSE

%check
%if %{with tests}
    %ctest
%endif

%files
%license %{_licensedir}/%{name}/LICENSE

# productid plugin
%if %{with productid_libdnf5_plugin}
%{_libdir}/libdnf5/plugins/productid.*
%config(noreplace) %{_sysconfdir}/dnf/libdnf5-plugins/productid.conf
%endif

# rhsm plugin
%if %{with rhsm_libdnf5_plugin}
%{_libdir}/libdnf5/plugins/rhsm.*
%config(noreplace) %{_sysconfdir}/dnf/libdnf5-plugins/rhsm.conf
%endif
%if %{with release_dnf5_command}
%{_libdir}/dnf5/plugins/release_cmd_plugin.so
%config(noreplace) %{_sysconfdir}/dnf/dnf5-plugins/release.conf
%endif

%changelog
%autochangelog
