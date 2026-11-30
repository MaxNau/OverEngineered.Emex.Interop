using OverEngineered.Emex.Interop.Tests;
using System.Runtime.InteropServices;
using System.Text;

namespace OverEngineered.Emex.Interop.E2E.Tests;

public sealed class PersonContractTests
{
    [Test]
    public async Task Person_CanBeRetrievedAsItsCAbiContract()
    {
        var person = NativeContractClient.Get<PersonAbi>((int)PersonContractId.Person);

        await AssertUtf8(person.Name, "Zoë\0River");
        await AssertUtf8(person.LastName, "山田");
    }

    [Test]
    public async Task Person_DistinguishesEmptyFromAbsentString()
    {
        var person = NativeContractClient.Get<PersonAbi>((int)PersonContractId.Person);

        await Assert.That(person.Empty.IsNull).IsFalse();
        await Assert.That(person.Empty.IsEmpty).IsTrue();
        await Assert.That(person.Empty.Length).IsEqualTo((nuint)0);
        await Assert.That(person.Empty.GetString()).IsEqualTo(string.Empty);

        await Assert.That(person.Absent.IsNull).IsTrue();
        await Assert.That(person.Absent.IsEmpty).IsTrue();
        await Assert.That(person.Absent.Length).IsEqualTo((nuint)0);
        await Assert.That(person.Absent.GetString()).IsNull();
    }

    [Test]
    public async Task Person_PreservesSupplementaryAndCombiningUnicode()
    {
        var person = NativeContractClient.Get<PersonAbi>((int)PersonContractId.Person);

        await AssertUtf8(person.Supplementary, "🌍");
        await AssertUtf8(person.Combining, "e\u0301");
    }

    [Test]
    public async Task Person_InvalidUtf8UsesReplacementCharacter()
    {
        var person = NativeContractClient.Get<PersonAbi>((int)PersonContractId.Person);

        await Assert.That(person.InvalidUtf8.Length).IsEqualTo((nuint)2);
        await Assert.That(person.InvalidUtf8.GetString()).IsEqualTo("\uFFFD(");
    }

    [Test]
    public async Task OwnedPerson_ProvidesReadableBorrowedViewsOfCppOwnedStrings()
    {
        var person = NativeContractClient.Get<OwnedPersonAbi>((int)PersonContractId.OwnedPerson);

        await AssertUtf8(person.Name, "Grace 🌍");
        await AssertUtf8(person.LastName, "Hopper");

        var secondRead = NativeContractClient.Get<OwnedPersonAbi>((int)PersonContractId.OwnedPerson);
        await Assert.That(secondRead.Name.AsSpan().SequenceEqual(person.Name.AsSpan())).IsTrue();
        await Assert.That(secondRead.LastName.AsSpan().SequenceEqual(person.LastName.AsSpan())).IsTrue();
    }

    [Test]
    public async Task UnknownContractId_Throws()
    {
        await Assert.That(() => NativeContractClient.Get<PersonAbi>(int.MaxValue))
            .Throws<InvalidOperationException>();
    }

    private static async Task AssertUtf8(NativeUtf8String value, string expected)
    {
        await Assert.That(value.IsNull).IsFalse();
        await Assert.That(value.Length)
            .IsEqualTo((nuint)Encoding.UTF8.GetByteCount(expected));
        await Assert.That(value.GetString()).IsEqualTo(expected);
    }

    private enum PersonContractId
    {
        Person = 1,
        OwnedPerson = 2
    }

    [StructLayout(LayoutKind.Sequential)]
    private struct PersonAbi
    {
        public NativeUtf8String Name;
        public NativeUtf8String LastName;
        public NativeUtf8String Empty;
        public NativeUtf8String Absent;
        public NativeUtf8String Supplementary;
        public NativeUtf8String Combining;
        public NativeUtf8String InvalidUtf8;
    }

    [StructLayout(LayoutKind.Sequential)]
    private struct OwnedPersonAbi
    {
        public NativeUtf8String Name;
        public NativeUtf8String LastName;
    }
}
