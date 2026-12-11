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
%bcond_without  upload_profile_dnf5_plugin

%if %{with clang}
BuildRequires:  clang
%else
BuildRequires:  gcc-c++ >= 10.1
%endif
BuildRequires:  cmake >= 3.21
BuildRequires:  pkgconfig(libcrypto)
BuildRequires:  pkgconfig(libdnf5)
# Following packages are required for all dnf5 plugins
%if %{with upload_profile_dnf5_plugin}
BuildRequires:  dnf5-devel
BuildRequires:  pkgconfig(libdnf5-cli)
%endif
BuildRequires:  pkgconfig(jsoncpp)
# libvarlink is require only by the rhsm and upload_profile plugin
%if %{with rhsm_libdnf5_plugin} || %{with upload_profile_dnf5_plugin}
BuildRequires:  pkgconfig(libvarlink)
%endif
# uuid is needed by rhsm and upload-profile plugins
%if %{with rhsm_libdnf5_plugin} || %{with upload_profile_dnf5_plugin}
BuildRequires:  pkgconfig(uuid)
%endif
%if %{with tests}
BuildRequires:  pkgconfig(gtest)
%endif

%description
This package provides libdnf5 plugins to interact with repositories
and subscriptions from the Red Hat entitlement platform; contains
rhsm and product-id plugins.

%prep
%autosetup -p1

%build
%cmake \
    -DWITH_TESTS=%{?with_tests:ON}%{!?with_tests:OFF} \
    \
    -DWITH_PLUGIN_PRODUCTID=%{?with_productid_libdnf5_plugin:ON}%{!?with_productid_libdnf5_plugin:OFF} \
    -DWITH_PLUGIN_RHSM=%{?with_rhsm_libdnf5_plugin:ON}%{!?with_rhsm_libdnf5_plugin:OFF} \
    -DWITH_PLUGIN_UPLOAD_PROFILE=%{?with_upload_profile_dnf5_plugin:ON}%{!?with_upload_profile_dnf5_plugin:OFF}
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
%{_libdir}/libdnf5/plugins/productid.*
%config(noreplace) %{_sysconfdir}/dnf/libdnf5-plugins/productid.conf

# rhsm plugin
%{_libdir}/libdnf5/plugins/rhsm.*
%config(noreplace) %{_sysconfdir}/dnf/libdnf5-plugins/rhsm.conf

# upload-profile plugin
%if %{with upload_profile_dnf5_plugin}
%{_libdir}/dnf5/plugins/upload_profile.*
%{_datadir}/dnf5/aliases.d/upload-profile-alias.conf
%endif

%changelog
%autochangelog
